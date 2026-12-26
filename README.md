# Détecteur de Fraude et Analyseur de Transactions Bancaires

Outil d'audit financier en langage C. Il lit un journal de transactions, établit le profil de chaque compte et signale les opérations suspectes.

## Fonctionnalités

- Lecture des transactions depuis `transactions.txt`
- Profil par compte : montant moyen, écart-type, nombre de transactions par jour
- Détection des montants anormaux par z-score
- Score de risque sur 100 pour chaque transaction
- Ajout d'une transaction depuis le menu
- Export d'un rapport d'audit dans `rapport.txt`

## Compilation et exécution

```
gcc fraude.c -o fraude -lm
./fraude
```

Sous Windows, lancer `.\fraude.exe`.

Le programme doit être lancé depuis le dossier qui contient `transactions.txt`.

## Format de `transactions.txt`

Une transaction par ligne, sans ligne de titre, dans l'ordre chronologique :

```
compte jour heure montant
```

Exemple : `101 9 3 900` signifie que le compte 101 a effectué une opération de 900 le jour 9 à 3 h.

## Calcul du score

| Règle | Points |
|---|---|
| Montant inhabituel : z × 20, avec z = (montant - moyenne) / écart-type | 0 à 70 |
| Opération avant 5 h du matin | 15 |
| Au moins 3 transactions déjà enregistrées le même jour | 15 |

- À partir de 60, la transaction devient une alerte. Elle n'est pas ajoutée à l'historique, pour ne pas fausser la moyenne.
- Le montant n'est évalué qu'à partir de 5 transactions dans l'historique du compte.

## Exemple d'alertes

```
Compte | Jour | Heure |  Montant | Z-score | Score
   102 |   12 |    2h |  2500.00 |   39.42 |  85%
   103 |   10 |   12h |    30.00 |    3.85 |  85%
   101 |    9 |    3h |   900.00 |  105.68 |  85%
```

## Notions du module utilisées

| Notion | Dans le code |
|---|---|
| Structures | `Transaction`, `Compte`, `Alerte` |
| Tableaux | `historique[MAX_TX]`, tableau circulaire des 20 dernières transactions |
| Pointeurs | `Compte **liste`, pour modifier la tête de liste dans une fonction |
| Listes chaînées | liste des comptes et liste des alertes |
| Fichiers | lecture de `transactions.txt`, écriture de `rapport.txt` |

## Limite

Les transactions saisies dans le menu ne sont pas enregistrées dans `transactions.txt`.

## Auteur

Mustapha Sghaier, TEK-UP University