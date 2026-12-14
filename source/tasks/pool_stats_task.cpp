#include "pool_stats_task.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ArduinoJson.h"
#include "crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "global_state.h"
#include "nvs_config.h"
#include "nvs.h"
#include "nvs_flash.h"

// La pool expose son API sur un port dédié, en HTTPS uniquement (le HTTP est refusé).
#define POOL_STATS_URL "https://chauffagistes-pool.fr:3000/api/stats/%s"
#define POOL_GLOBAL_URL "https://chauffagistes-pool.fr:3000/api/pool"

static char s_reponse[4096];
static int s_longueur = 0;

static esp_err_t sur_reception(esp_http_client_event_t *evt)
{
    if (evt->event_id == HTTP_EVENT_ON_DATA) {
        int place = (int) sizeof(s_reponse) - s_longueur - 1;
        if (place > 0) {
            int copie = evt->data_len < place ? evt->data_len : place;
            memcpy(s_reponse + s_longueur, evt->data, copie);
            s_longueur += copie;
        }
    }
    return ESP_OK;
}

double PoolStats::enTeraHash(const char *texte)
{
    if (!texte || !*texte) {
        return -1;
    }
    char *fin = nullptr;
    double valeur = strtod(texte, &fin);
    if (!fin) {
        return -1;
    }
    switch (*fin) {
        case 'P': return valeur * 1000.0;
        case 'T': return valeur;
        case 'G': return valeur / 1000.0;
        case 'M': return valeur / 1000000.0;
        case 'K': return valeur / 1000000000.0;
        default:  return valeur / 1e12;   // valeur brute en H/s
    }
}

// L'anneau tient dans 248 octets : index, remplissage, puis les 120 mesures en TH/s.
struct InstantaneHistorique {
    int32_t index;
    int32_t remplis;
    uint16_t points[120];
};

void PoolStats::interrogerPool()
{
    s_longueur = 0;
    memset(s_reponse, 0, sizeof(s_reponse));

    esp_http_client_config_t config = {};
    config.url = POOL_GLOBAL_URL;
    config.event_handler = sur_reception;
    config.crt_bundle_attach = crt_bundle_attach;
    config.timeout_ms = 15000;
    config.buffer_size = 1024;
    config.buffer_size_tx = 512;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = client ? esp_http_client_perform(client) : ESP_FAIL;
    int statut = client ? esp_http_client_get_status_code(client) : 0;
    if (client) {
        esp_http_client_cleanup(client);
    }
    if (err != ESP_OK || statut != 200 || s_longueur <= 0) {
        ESP_LOGW(TAG, "pool globale : echec (%s, HTTP %d)", esp_err_to_name(err), statut);
        return;
    }

    JsonDocument filtre;
    filtre["hashrates"]["hashrate1m"] = true;
    filtre["runtime"]["runtime"] = true;
    filtre["runtime"]["Workers"] = true;
    filtre["shares"]["bestshare"] = true;

    JsonDocument doc;
    DeserializationError e =
        deserializeJson(doc, s_reponse, s_longueur, DeserializationOption::Filter(filtre));
    if (e) {
        ESP_LOGW(TAG, "pool globale : JSON illisible (%s)", e.c_str());
        return;
    }
    m_poolThs = enTeraHash(doc["hashrates"]["hashrate1m"] | "");
    m_poolWorkers = doc["runtime"]["Workers"] | -1;
    m_poolRuntimeS = doc["runtime"]["runtime"] | -1;
    double record = doc["shares"]["bestshare"] | -1.0;
    m_poolBestShareG = record > 0 ? record / 1e9 : -1;
    ESP_LOGI(TAG, "pool : %.0f TH/s · %d workers · runtime %lld s · meilleur share %.0f G",
             m_poolThs, m_poolWorkers, (long long) m_poolRuntimeS, m_poolBestShareG);
}

void PoolStats::chargerHistorique()
{
    nvs_handle_t h;
    if (nvs_open("poolhist", NVS_READONLY, &h) != ESP_OK) {
        return;
    }
    InstantaneHistorique instantane = {};
    size_t taille = sizeof(instantane);
    if (nvs_get_blob(h, "anneau", &instantane, &taille) == ESP_OK && taille == sizeof(instantane)) {
        if (instantane.index >= 0 && instantane.index < NB_POINTS && instantane.remplis >= 0 &&
            instantane.remplis <= NB_POINTS) {
            memcpy(m_histo, instantane.points, sizeof(m_histo));
            m_histoIndex = instantane.index;
            m_histoRemplis = instantane.remplis;
            ESP_LOGI(TAG, "historique recupere : %d mesures sur %d", m_histoRemplis, NB_POINTS);
        }
    }
    nvs_close(h);
}

// ---------------------------------------------------------------------------------------
// Écriture NVS : tâche dédiée à pile en RAM interne.
//
// La tâche "pool stats" tourne sur une pile PSRAM (xTaskCreatePSRAM, main.cpp). Or
// nvs_set_blob/nvs_commit écrivent en flash, ce qui DÉSACTIVE LE CACHE : une pile en PSRAM
// n'est accessible qu'à travers ce cache, le CPU perd donc l'accès à sa propre pile et
// panique. Mesuré sur la machine : SYSTEM.RESET_PANIC tous les SAUVE_TOUTES mesures, soit
// un redémarrage toutes les 10 minutes (uptime relevé : 633 s).
// C'est la règle que nvs_config.cpp énonce : l'écriture NVS doit partir d'une tâche à pile
// en RAM interne. La pile ci-dessous est STATIQUE (BSS), donc en RAM interne par
// construction — pas besoin de parier sur ce que malloc placerait en PSRAM.
static EventGroupHandle_t s_egSauvegarde = nullptr;
#define BIT_SAUVE BIT0
#define BIT_CHARGE_FINI BIT1

static StaticTask_t s_tcbEcriture;
// Attention : sur Xtensa, StackType_t fait 1 OCTET — la taille du tableau est donc
// directement en octets, pas en mots. nvs_open/nvs_set_blob/nvs_commit dépassent
// largement 768 octets : une pile de cette taille déclenche
// « Stack canary watchpoint triggered (pool nvs) ». Le firmware d'origine alloue
// 4096 octets pour sa propre tâche d'écriture NVS (nvs_config.cpp) : même valeur ici.
static StackType_t s_pileEcriture[4096];

static void tache_ecriture_nvs(void *pvParameters)
{
    // La LECTURE de l'anneau passe par ici aussi : nvs_get_blob désactive le cache comme
    // nvs_commit. Au tout premier demarrage la cle n'existe pas, l'appel ne lit rien et
    // rien ne se voyait ; des qu'un anneau est enregistre, la lecture plante au boot.
    POOL_STATS.chargerHistorique();
    xEventGroupSetBits(s_egSauvegarde, BIT_CHARGE_FINI);
    while (true) {
        xEventGroupWaitBits(s_egSauvegarde, BIT_SAUVE, pdTRUE, pdFALSE, portMAX_DELAY);
        POOL_STATS.ecrireHistoriqueNvs();
    }
}

void PoolStats::sauvegarderHistorique()
{
    // La tâche "pool stats" ne touche jamais la flash elle-même : elle signale.
    if (s_egSauvegarde) {
        xEventGroupSetBits(s_egSauvegarde, BIT_SAUVE);
    }
}

void PoolStats::ecrireHistoriqueNvs()
{
    nvs_handle_t h;
    if (nvs_open("poolhist", NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    InstantaneHistorique instantane = {};
    instantane.index = m_histoIndex;
    instantane.remplis = m_histoRemplis;
    memcpy(instantane.points, m_histo, sizeof(instantane.points));
    esp_err_t err = nvs_set_blob(h, "anneau", &instantane, sizeof(instantane));
    if (err == ESP_OK) {
        nvs_commit(h);
    } else {
        ESP_LOGW(TAG, "sauvegarde de l'historique impossible : %s", esp_err_to_name(err));
    }
    nvs_close(h);
}

void PoolStats::taskWrapper(void *pvParameters)
{
    ((PoolStats *) pvParameters)->task();
}

void PoolStats::task()
{
    // tâche d'écriture NVS, pile statique en RAM interne (voir tache_ecriture_nvs).
    // Elle porte AUSSI la lecture de l'anneau : le lire depuis la tâche à pile PSRAM plante
    // dès que l'anneau existe en NVS (nvs_get_blob désactive le cache).
    if (!s_egSauvegarde) {
        s_egSauvegarde = xEventGroupCreate();
        if (s_egSauvegarde) {
            xTaskCreateStatic(tache_ecriture_nvs, "pool nvs", 4096, NULL, 2, s_pileEcriture,
                              &s_tcbEcriture);
            // garde-fou : on n'attend pas la lecture plus de 2 s
            xEventGroupWaitBits(s_egSauvegarde, BIT_CHARGE_FINI, pdTRUE, pdFALSE,
                                pdMS_TO_TICKS(2000));
        } else {
            ESP_LOGW(TAG, "groupe d'evenements indisponible : historique non persistant");
        }
    }

    // on laisse au réseau le temps de monter : inutile de solliciter le TLS pour rien
    vTaskDelay(pdMS_TO_TICKS(30000));

    while (true) {
        char *utilisateur = Config::getStratumUser();
        if (!utilisateur || !*utilisateur) {
            if (utilisateur) free(utilisateur);
            vTaskDelay(pdMS_TO_TICKS(PERIODE_S * 1000));
            continue;
        }
        // le nom complet ("adresse.Nerd") permet de retrouver cette machine dans la liste des
        // workers ; l'adresse seule sert aux statistiques d'adresse
        char nomWorker[128];
        snprintf(nomWorker, sizeof(nomWorker), "%s", utilisateur);
        char adresse[128];
        snprintf(adresse, sizeof(adresse), "%s", utilisateur);
        char *point = strchr(adresse, '.');
        if (point) {
            *point = '\0';
        }
        free(utilisateur);

        char url[256];
        snprintf(url, sizeof(url), POOL_STATS_URL, adresse);

        s_longueur = 0;
        memset(s_reponse, 0, sizeof(s_reponse));

        esp_http_client_config_t config = {};
        config.url = url;
        config.event_handler = sur_reception;
        config.crt_bundle_attach = crt_bundle_attach;
        config.timeout_ms = 15000;
        config.buffer_size = 2048;
        config.buffer_size_tx = 1024;

        size_t interne_avant = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        esp_http_client_handle_t client = esp_http_client_init(&config);
        esp_err_t err = client ? esp_http_client_perform(client) : ESP_FAIL;
        int statut = client ? esp_http_client_get_status_code(client) : 0;
        if (client) {
            esp_http_client_cleanup(client);
        }
        size_t interne_apres = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);

        if (err == ESP_OK && statut == 200 && s_longueur > 0) {
            // filtre : on ne garde que les totaux, jamais la liste des workers
            JsonDocument filtre;
            filtre["globalStats"]["hashrate1m"] = true;
            filtre["globalStats"]["hashrate5m"] = true;
            filtre["globalStats"]["hashrate1hr"] = true;
            filtre["globalStats"]["hashrate1d"] = true;
            filtre["globalStats"]["hashrate7d"] = true;
            filtre["globalStats"]["workers"] = true;
            filtre["globalStats"]["bestshare"] = true;
            filtre["globalStats"]["shares"] = true;
            // l'index 0 fait appliquer ce filtre à TOUS les éléments du tableau
            filtre["workers"][0]["workername"] = true;
            filtre["workers"][0]["hashrate1m"] = true;

            JsonDocument doc;
            DeserializationError e = deserializeJson(doc, s_reponse, s_longueur,
                                                     DeserializationOption::Filter(filtre));
            if (!e) {
                JsonObject g = doc["globalStats"];
                m_totalThs = enTeraHash(g["hashrate1m"] | "");
                m_ths5m = enTeraHash(g["hashrate5m"] | "");
                m_ths1h = enTeraHash(g["hashrate1hr"] | "");
                m_ths1d = enTeraHash(g["hashrate1d"] | "");
                m_ths7d = enTeraHash(g["hashrate7d"] | "");
                m_workers = g["workers"] | 0;
                double record = g["bestshare"] | -1.0;
                m_bestShareG = record > 0 ? record / 1e9 : -1;
                double parts = g["shares"] | -1.0;
                m_shares = parts > 0 ? parts / 1e9 : -1;   // la pool compte la difficulté cumulée

                // cette machine, telle que la pool la voit : c'est l'écart avec le hashrate local
                // qui révèle les rejets que le mineur ne compte pas
                m_workerLocalThs = -1;
                for (JsonObject w : doc["workers"].as<JsonArray>()) {
                    if (strcmp(w["workername"] | "", nomWorker) == 0) {
                        m_workerLocalThs = enTeraHash(w["hashrate1m"] | "");
                        break;
                    }
                }

                // une mesure de plus dans l'anneau, et sauvegarde une fois sur dix
                if (m_totalThs >= 0) {
                    m_histo[m_histoIndex] = (uint16_t) (m_totalThs > 65535 ? 65535 : m_totalThs);
                    m_histoIndex = (m_histoIndex + 1) % NB_POINTS;
                    if (m_histoRemplis < NB_POINTS) {
                        m_histoRemplis++;
                    }
                    if (++m_compteurSauvegarde >= SAUVE_TOUTES) {
                        m_compteurSauvegarde = 0;
                        sauvegarderHistorique();
                    }
                }

                m_maj = (int64_t) (esp_timer_get_time() / 1000000);
                m_valide = true;
                ESP_LOGI(TAG,
                         "adresse OK : %.1f TH/s (5m %.1f, 1h %.1f, 1d %.1f, 7d %.1f) · %d workers · "
                         "record %.1f G · machine %.2f TH/s · %d mesures · RAM %+d o",
                         m_totalThs, m_ths5m, m_ths1h, m_ths1d, m_ths7d, m_workers, m_bestShareG,
                         m_workerLocalThs, m_histoRemplis,
                         (int) interne_apres - (int) interne_avant);
            } else {
                ESP_LOGW(TAG, "JSON illisible (%s) sur %d octets", e.c_str(), s_longueur);
            }
        } else {
            ESP_LOGW(TAG, "echec (%s, HTTP %d, %d octets) · RAM interne %+d o",
                     esp_err_to_name(err), statut, s_longueur,
                     (int) interne_apres - (int) interne_avant);
        }

        // une seconde requête, plus légère, pour l'état de la pool entière
        interrogerPool();

        vTaskDelay(pdMS_TO_TICKS(PERIODE_S * 1000));
    }
}
