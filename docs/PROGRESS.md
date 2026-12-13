# Updating the project dashboard

Open **Progress.command** in the Galactic Genie checkout. The local page shows the current checklist, the date and revision of each measured result, and changes since the first snapshot. The launcher checks for new evidence once a minute until its terminal closes. To generate once, run `python3 script/project_progress.py`. The output is in `~/Library/Application Support/Galactic Genie/Research/Project progress/index.html`.

After each comparison milestone, publish the results before reporting progress. The collector reads the latest archived `windows-reference/*/gameplay-suite.log` and desktop smoke log. The normal desktop smoke and sanitizer gameplay commands publish completed runs automatically once the dashboard inputs directory exists, at `Project progress/inputs/gameplay-suite.log` or `Project progress/inputs/desktop-smoke.log`. Publish complete logs atomically. A completed run supersedes older runs in its family. Failed or timed-out local attempts are kept in a sibling `-failed.log`. They update only the checks they reached. The dashboard links the attempt and keeps dated evidence for the other checks. In the archived conversion, projectile and flight comparison families the collector reads the actual case tables.

For another result, add a JSON observation to `Project progress/observations/` and refresh. The evidence path is relative to Research. Use the actual observation date with a UTC offset. Record the tested revision and the full applicable denominator. Example structure:

```json
{"check":"seed2","passed":0,"total":1,"recorded_at":"2026-12-04T01:15:00+01:00","revision":"559c845","evidence":"Project progress/inputs/seed2-559.txt","detail":"No native winner at the Windows endpoint of 3,910,134 ms."}
```

All cases for a check must pass for that check to count. The percentage uses equally weighted checklist items, including unverified ones. Expanding Fronts has its own denominator. Keep check IDs stable when editing the scope in `progress_checks.tsv`. Each saved history entry retains the outcomes and denominator used at that time. The build identifier in the footer identifies the checkout, while each evidence row identifies its own run.

On the development Mac, the per-user launchd job `local.galactic-genie.progress` also refreshes this page every five minutes during a logged-in session, including while the viewer is closed. It reads local results and writes the dashboard. It does not start game tests. See the last run with `launchctl print gui/$(id -u)/local.galactic-genie.progress`. The launcher also works on installations without this job.

Comparison archives can also carry observations in `windows-reference/<comparison>/progress/*.json`. Set `"partial": true` when the measured cases cover only part of the criterion. Passing the tested subset leaves that check unverified and displays the actual counts. A measured counterexample still marks a difference.

Run `python3 script/test_skirmish.py --original-ai` with the usual `SWGB_GAME_DIR` to publish the four-seed Arid Conquest test automatically. For a separate prebuilt test, archive the completed `skirmish-test <Data> --original-ai` output as `windows-reference/<comparison>/original-ai.log` and its process exit code as `original-ai.exit` alongside the tested revision. The dashboard reads all four outcomes, including games still in play at the simulation limit. This series measures native game completion against an idle opponent.

For independent comparisons under one criterion, give each observation a stable `series` name. The dashboard keeps the newest result for each name, displays its fraction and evidence under that check and records changes in history. A passing subset leaves the full criterion open. A newer counterexample marks a measured difference.

## Coverage areas

The dashboard groups the 40 base-game checks into three views. Features covers available actions and workflows. Compatibility covers reference behavior, map data and Windows interoperability. Design covers presentation, typography and audio. Each criterion has one primary area in the final column of `script/progress_checks.tsv`. An area lists its outstanding checks with links to the evidence below. Expanding Fronts stays separate. Changing the area of a check leaves its evidence and contribution to the overall score intact.
