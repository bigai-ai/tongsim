# Run the Baseline Policy

Complete the [quickstart](../../quickstart/residents.md), keep its model environment variables, and leave the UE scene running in Play. Run the commands below from the repository root.

## Start a resident {#prepare-experiment}

Use the bundled `examples/survival/configs/default.json` to run one resident:

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 --max-actions 0 --no-resume --output-dir runs/resident_baseline
```

The resident chooses movement, work, consumption, or rest based on its current state. Use `[` and `]` in UE to switch observation targets and inspect messages in the logs. To observe conversations between residents, use `--agent-ids 1 2 3` instead.

## View the results

The terminal logs `started` when startup succeeds. `action_dispatch` and `action_completion` record dispatch and completion results. Follow the resident to observe movement and venue activities. Logs are saved under `runs/resident_baseline/`.

Press **Ctrl+C** to stop Python, then stop UE Play. For a fresh run, restart Play and select a new output directory.

## Optional: edit the decision prompt {#edit-decision-prompt}

Open `examples/survival/agents/prompts/survival.py`. Add the following rule under `Rules:` in the string returned by `build_survival_prompt`, keeping the existing action names and output format:

```text
- For a recovery purchase, choose quantity=1 first and observe its result before purchasing again.
```

Save the file, restart UE Play and Python, and change the output directory in the command to `runs/resident_modified`. Observe the purchase quantities and execution results.

Prompts change decision preferences; UE determines service eligibility and settlement. The existing prompt's assumption that rest does not restore scores is a policy assumption. Actual venue rest effects depend on UE settings and natural decay.

See [scene and runtime configuration](../../guides/human_interaction.md) for profiles, venues, and resume options, or the [resident API](../../api/survival_residents.md) for action interfaces.
