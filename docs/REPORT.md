# Verslag Plants vs. Zombies (concept)

> Dit is een geraamte: vul het aan terwijl je bouwt en schrijf het in je eigen woorden.
> Mikpunt is ongeveer twee A4-pagina's; herhaal niet wat al in de opdracht staat.

**Repository:** https://github.com/beeckey/PlantsVSZombies

## Ontwerpkeuzes

Zie `CLASS-DIAGRAMS.md` voor de diagrammen. Leg hier kort uit waarom je voor deze keuzes ging:

- Eén ingang voor acties via `Command`, zodat GUI en replay hetzelfde doen.
- `Lawn` bewaart de planten in een grid.
- `Score` en `HighscoreTable` zijn gesplitst, ook al legt de opdracht de highscores bij `Score`.
- Basic, Conehead en Buckethead zijn één klasse, omdat ze alleen in data verschillen.

## Regelcombinaties die de opdracht niet beschrijft

Nog te kiezen en te beschrijven:

| Situatie | Gekozen gedrag |
|---|---|
| Pole Vaulter bereikt een gewapende Potato Mine | |
| Erwt gaat door twee Torchwoods | |
| Frozen pea gaat door twee Torchwoods | |
| Duur van de vault (staat niet in de config) | |
| Vertraagde Newspaper Zombie wordt woedend | |

## Extra's en score

Beschrijf hier eventuele extra scorefactoren en eigen toevoegingen.

## Gebruik van AI

Claude Code (Anthropic) is tot nu toe gebruikt voor:

- de lege klassebestanden en de mappenstructuur;
- de feedback op het ontwerp, en de diagrammen op basis daarvan.

Vul dit aan met wat er daarna nog bijkomt.
