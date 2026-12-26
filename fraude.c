/* Detecteur de fraude bancaire
   Compilation : gcc fraude.c -o fraude -lm */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define MAX_TX 20   /* taille de l'historique d'un compte */
#define MIN_TX 5    /* historique minimum pour juger un montant */
#define SEUIL  60   /* score a partir duquel on cree une alerte */

/* ---------- 1. STRUCTURES ---------- */

typedef struct {
    int compte, jour, heure;
    float montant;
} Transaction;

typedef struct Compte {
    int id;
    int nb;                          /* nombre total de transactions */
    int premierJour, dernierJour;
    Transaction historique[MAX_TX];  /* les dernieres transactions */
    struct Compte *suivant;
} Compte;

typedef struct Alerte {
    Transaction t;
    float zscore;
    int score;
    struct Alerte *suivant;
} Alerte;

/* ---------- 2. COMPTES (liste chainee) ---------- */

/* Cherche un compte ; s'il n'existe pas, le cree en tete de liste */
Compte *trouverCompte(Compte **liste, int id) {
    for (Compte *c = *liste; c != NULL; c = c->suivant)
        if (c->id == id) return c;

    Compte *c = calloc(1, sizeof(Compte));
    if (c == NULL) exit(1);
    c->id = id;
    c->suivant = *liste;
    *liste = c;
    return c;
}

/* Tableau circulaire : la nouvelle transaction ecrase la plus ancienne */
void ajouterHistorique(Compte *c, Transaction t) {
    if (c->nb == 0) c->premierJour = t.jour;
    c->dernierJour = t.jour;
    c->historique[c->nb % MAX_TX] = t;
    c->nb++;
}

/* ---------- 3. STATISTIQUES ---------- */

int taille(Compte *c) {
    return c->nb < MAX_TX ? c->nb : MAX_TX;
}

float moyenne(Compte *c) {
    float somme = 0;
    for (int i = 0; i < taille(c); i++)
        somme += c->historique[i].montant;
    return c->nb ? somme / taille(c) : 0;
}

float ecartType(Compte *c) {
    float m = moyenne(c), somme = 0;
    for (int i = 0; i < taille(c); i++)
        somme += pow(c->historique[i].montant - m, 2);
    return c->nb ? sqrt(somme / taille(c)) : 0;
}

/* Nombre moyen de transactions par jour */
float frequence(Compte *c) {
    return (float)c->nb / (c->dernierJour - c->premierJour + 1);
}

/* z = (montant - moyenne) / ecart-type */
float calculerZ(Compte *c, float montant) {
    if (c->nb < MIN_TX) return 0;
    float m = moyenne(c), e = ecartType(c);
    if (e < 0.1 * m) e = 0.1 * m;    /* evite la division par zero */
    return (montant - m) / e;
}

/* ---------- 4. DETECTION ---------- */

/* Score sur 100 = montant (70) + nuit (15) + rafale (15) */
int calculerScore(Compte *c, Transaction t, float z) {
    int score = 0, memeJour = 0;

    if (z > 0) score = z * 20 > 70 ? 70 : z * 20;
    if (t.heure < 5) score += 15;

    for (int i = 0; i < taille(c); i++)
        if (c->historique[i].jour == t.jour) memeJour++;
    if (memeJour >= 3) score += 15;

    return score;
}

void ajouterAlerte(Alerte **liste, Transaction t, float z, int score) {
    Alerte *a = malloc(sizeof(Alerte));
    if (a == NULL) exit(1);
    a->t = t;
    a->zscore = z;
    a->score = score;
    a->suivant = *liste;
    *liste = a;
}

/* Suspecte -> alerte ; normale -> historique du compte */
void analyser(Compte **comptes, Alerte **alertes, Transaction t) {
    Compte *c = trouverCompte(comptes, t.compte);
    float z = calculerZ(c, t.montant);
    int score = calculerScore(c, t, z);

    if (score >= SEUIL) ajouterAlerte(alertes, t, z, score);
    else ajouterHistorique(c, t);
}

/* ---------- 5. FICHIERS ---------- */

/* Format d'une ligne : compte jour heure montant */
void charger(char *nom, Compte **comptes, Alerte **alertes) {
    Transaction t;
    FILE *f = fopen(nom, "r");
    if (f == NULL) { printf("Fichier %s introuvable\n", nom); return; }

    while (fscanf(f, "%d %d %d %f", &t.compte, &t.jour, &t.heure, &t.montant) == 4)
        analyser(comptes, alertes, t);
    fclose(f);
}

/* Ecrit les alertes dans f : un fichier, ou stdout pour l'ecran */
void ecrireAlertes(FILE *f, Alerte *a) {
    fprintf(f, "Compte | Jour | Heure |  Montant | Z-score | Score\n");
    for (; a != NULL; a = a->suivant)
        fprintf(f, "%6d | %4d | %4dh | %8.2f | %7.2f | %3d%%\n", a->t.compte,
                a->t.jour, a->t.heure, a->t.montant, a->zscore, a->score);
}

void exporter(char *nom, Alerte *alertes) {
    FILE *f = fopen(nom, "w");
    if (f == NULL) { printf("Erreur d'ecriture\n"); return; }
    fprintf(f, "=== RAPPORT D'AUDIT ===\n");
    ecrireAlertes(f, alertes);
    fclose(f);
    printf("Rapport cree : %s\n", nom);
}

/* ---------- 6. MENU ---------- */

void afficherComptes(Compte *c) {
    printf("Compte | Nb tx |  Moyenne | Ecart-type | Tx/jour\n");
    for (; c != NULL; c = c->suivant)
        printf("%6d | %5d | %8.2f | %10.2f | %7.2f\n",
               c->id, c->nb, moyenne(c), ecartType(c), frequence(c));
}

void liberer(Compte *c, Alerte *a) {
    while (c != NULL) { Compte *s = c->suivant; free(c); c = s; }
    while (a != NULL) { Alerte *s = a->suivant; free(a); a = s; }
}

int main(void) {
    Compte *comptes = NULL;
    Alerte *alertes = NULL;
    Transaction t;
    int choix;

    /* ---------- Changer le chemin du fichier ; (chemin absolu) ---------- */
    charger("C:/Users/Mostfa/Documents/9raya/c/mini projet/transactions.txt", &comptes, &alertes);

    do {
        printf("\n1. Comptes  2. Alertes  3. Nouvelle transaction  "
               "4. Exporter  0. Quitter\nChoix : ");
        if (scanf("%d", &choix) != 1) break;

        switch (choix) {
            case 1: afficherComptes(comptes); break;
            case 2: ecrireAlertes(stdout, alertes); break;
            case 3:
                printf("Compte jour heure montant : ");
                if (scanf("%d %d %d %f", &t.compte, &t.jour, &t.heure, &t.montant) == 4)
                    analyser(&comptes, &alertes, t);
                break;
            /* ---------- Changer le chemin du fichier ; (chemin absolu) ---------- */
            case 4: exporter("C:/Users/Mostfa/Documents/9raya/c/mini projet/rapport.txt", alertes); break;
        }
    } while (choix != 0);

    liberer(comptes, alertes);
    return 0;
}