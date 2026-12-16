# Milo Speak release checklist

For every release, list every added or changed spoken command before packaging. Do not release a command until all of the following are checked:

1. Add the canonical phrase and intentional aliases to the keyword or intent registry. Document required context (such as active music), and do not guess on high-impact actions.
2. Add a Milo Guide answer with the exact phrase, required context, expected result, and any confirmation or safety step. Route device-help questions to the Guide or its deterministic help table without executing the command.
3. Test the canonical phrase, each alias, context that should reject it, a negated or unrelated phrase, and the Guide answer. For actions that change state, check the result and verify that a help question or ambiguous phrase changes nothing.
4. Run the current router, Guide, keyword, and feature-specific tests. If a change affects microphone or device behavior, mark hardware validation separately from host tests.
5. For compatible Wi-Fi releases, include the signed index, matching firmware, and corresponding source. Verify version ordering, matching hashes, and that a failed download or transfer does not select another boot slot.

No exceptions for “small” commands or aliases. If it sounds like a command a user can say, it needs a keyword entry and an answer in Milo Guide.

## Required commercial distribution checks

Every new distribution build must also pass the [commercial release gate](commercial-release.md)
on the exact staged artifacts before upload. A GitHub preview is not a retail
clearance. Leave the live Wi-Fi feed unchanged when evidence is incomplete.
