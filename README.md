# Shuttle bus project


### Branches

We gebruiken de volgende branches in GitLab:

```
main              → werkende versie van gedeelde opdrachten, alleen mergen via merge request
dev               → hier werken we aan gedeelde opdrachten, feature branches komen hieruit
```

### Afspraken

- Elke nieuwe feature krijgt zijn eigen branch
- Samenvoegen mag alleen via een Merge Request
- Een MR heeft minimaal één goedkeuring nodig voordat hij gemerged wordt
- Als er conflicten zijn lossen we dat samen op
- Bugs en taken bijhouden we via de GitLab issue tracker (`bug`, `feature`, `docs`)
---

## Codeconventies

| Onderwerp | Afspraak |
|-----------|----------|
| Stijl | PEP 8, max 79 tekens per regel, 4 spaties inspringing |
| Klassen | `PascalCase` |
| Functies & variabelen | `snake_case` |
| Constanten | `UPPER_CASE` |
| Docstrings | Elke klasse en publieke methode krijgt er een |
| Commits | `<type>: <beschrijving>` bijv. `feat: route klasse toegevoegd` |
| Taal code | Engels |
| Taal documentatie | Nederlands |

Commit types die we gebruiken: `feat`, `fix`, `docs`, `refactor`, `test`

---

