# Running the tests

Use the [setup instructions](../README.md#build) and run commands from the project root.

| Command | Coverage | Requires |
| --- | --- | --- |
| `make test-tools` | Documentation links, local includes, performance budgets and malformed reports | Python 3 |
| `make test-core` | Shared Blood unit tests for playback, keyboard, stream selection, queue, stations and navigation | Blood and Python 3 |
| `make test-macos` | Classic bridge assertions, guide and video details, PiP aspect fit and edge pixels | Apple silicon Mac and build dependencies |
| `make test` | All of the above applicable to the host | No live playback |
| `make build` | Desktop package tests, headless libmpv, compilation and Mac signing | Desktop dependencies |
| `make eval-build` | Compile the separate desktop evaluation app | Mac |
| `make regression` | Desktop interaction and streaming scenarios plus performance budgets | Mac, network, inactive Space |
| `python3 eval/visual.py` | Compare fixed UI scenes with Classic | Mac, evaluation app, inactive Space and full Git history |

Keep Blood unit tests beside their packages in [core](../core/rules_test.blood) and [desktop](../desktop/portable/tests.blood). Add offline Cocoa fixtures under [macos](macos/) and register them in [check.sh](../eval/check.sh). See [live evaluations](../eval/README.md) for the separate harness. The GitHub workflow builds that harness without launching it. Run the live and visual gates locally before merging playback or UI changes.
