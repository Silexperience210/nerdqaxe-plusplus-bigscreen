#pragma once

#include <stdint.h>

/**
 * Statistiques de l'adresse sur la pool des Chauffagistes, récupérées en HTTPS par la machine
 * elle-même (aucune dépendance à un autre outil allumé).
 *
 * Choix dictés par la mesure de mémoire du firmware :
 *  - la tâche vit sur une pile PSRAM (xTaskCreatePSRAM), pas en RAM interne ;
 *  - mbedTLS alloue ses tampons en PSRAM (mbedtls_platform_set_calloc_free dans main.cpp) ;
 *  - la réponse JSON (2,1 Ko) est filtrée à l'analyse : des workers on ne garde que le nom et
 *    le hashrate 1 min, jamais les 43 entrées complètes ;
 *  - une seule requête à la fois, toutes les 60 s.
 *
 * L'historique est un anneau de 120 mesures (2 heures) en RAM, sauvegardé en NVS toutes les
 * 10 mesures. On évite ainsi d'user la flash (144 écritures/jour au lieu de 1440) tout en
 * conservant la courbe au redémarrage.
 */
class PoolStats {
  private:
    const char *TAG = "PoolStats";
    static constexpr int BUFFER_SIZE = 4096;   // la réponse réelle pèse 2 145 octets
    static constexpr int PERIODE_S = 60;

    static constexpr int NB_POINTS = 120;      // 120 minutes d'historique
    static constexpr int SAUVE_TOUTES = 10;    // une écriture NVS toutes les 10 mesures

    // conversions depuis les chaînes de la pool ("278T", "43.9T", "531G")
    static double enTeraHash(const char *texte);

    volatile bool m_valide = false;
    volatile double m_totalThs = -1;     // total de l'adresse, en TH/s, 1 minute
    volatile double m_ths5m = -1;
    volatile double m_ths1h = -1;
    volatile double m_ths1d = -1;
    volatile double m_ths7d = -1;
    volatile int m_workers = 0;
    volatile double m_bestShareG = -1;   // record de difficulté, en G
    volatile double m_shares = -1;       // somme des difficultés des shares, en G
    volatile double m_workerLocalThs = -1;  // cette machine, vue par la pool
    volatile int64_t m_maj = 0;          // dernier succès (secondes)

    // état de la pool entière (/api/pool) : sans historique des blocs trouvés, on ne peut pas
    // calculer une luck entre deux blocs. Mais la pool publie son runtime, son hashrate et son
    // meilleur share : si ce dernier reste sous la difficulté réseau, elle n'a jamais trouvé de
    // bloc, et sa luck en cours vaut runtime / temps attendu.
    volatile double m_poolThs = -1;
    volatile int m_poolWorkers = -1;
    volatile double m_poolBestShareG = -1;
    volatile int64_t m_poolRuntimeS = -1;
    int m_compteurSauvegarde = 0;

    // anneau des mesures : TH/s arrondis, 0 = emplacement jamais rempli
    uint16_t m_histo[NB_POINTS] = {0};
    int m_histoIndex = 0;                // où écrire la prochaine mesure
    int m_histoRemplis = 0;              // combien de mesures valides

    void interrogerPool();
    void sauvegarderHistorique();

  public:
    /// Lit l'anneau en NVS. Même contrainte que l'écriture : la LECTURE de la flash
    /// désactive aussi le cache, donc une pile PSRAM devient inaccessible. À n'appeler
    /// que depuis la tâche à pile statique.
    void chargerHistorique();
    static void taskWrapper(void *pvParameters);
    void task();

    /// Écrit l'anneau en NVS. À n'appeler QUE depuis une tâche dont la pile est en RAM
    /// interne : nvs_commit() écrit en flash, ce qui désactive le cache, et une pile en PSRAM
    /// devient alors inaccessible au CPU — le CPU panique (SYSTEM.RESET_PANIC). C'est la règle
    /// documentée dans nvs_config.cpp, qui centralise pour cette raison toute écriture NVS.
    void ecrireHistoriqueNvs();

    bool valide() const { return m_valide; }
    double totalThs() const { return m_totalThs; }
    double ths5m() const { return m_ths5m; }
    double ths1h() const { return m_ths1h; }
    double ths1d() const { return m_ths1d; }
    double ths7d() const { return m_ths7d; }
    int workers() const { return m_workers; }
    double bestShareG() const { return m_bestShareG; }
    double sharesG() const { return m_shares; }
    double workerLocalThs() const { return m_workerLocalThs; }
    int64_t derniereMaj() const { return m_maj; }
    double poolThs() const { return m_poolThs; }
    int poolWorkers() const { return m_poolWorkers; }
    double poolBestShareG() const { return m_poolBestShareG; }
    int64_t poolRuntimeS() const { return m_poolRuntimeS; }

    int pointsHistorique() const { return m_histoRemplis; }
    int capaciteHistorique() const { return NB_POINTS; }

    /// i = 0 pour la mesure la plus ancienne, pointsHistorique()-1 pour la plus récente.
    uint16_t historique(int i) const {
        if (i < 0 || i >= m_histoRemplis) {
            return 0;
        }
        int debut = (m_histoIndex - m_histoRemplis + NB_POINTS * 2) % NB_POINTS;
        return m_histo[(debut + i) % NB_POINTS];
    }
};
