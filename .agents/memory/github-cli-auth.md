---
name: GitHub CLI authentication
description: Durable guidance for GitHub remote access in this workspace.
---

The GitHub App connection can be attached successfully while local Git HTTPS pushes still fail with an invalid-token error; a successful public fetch does not prove write authentication.

**Why:** A repository in this workspace showed working public reads but rejected pushes after the GitHub App connection was accepted, and SSH had no configured key or agent.

**How to apply:** Test `git fetch` and `git push` independently. If push fails, use a properly scoped GitHub credential helper/PAT stored outside chat or configure an SSH key whose public half is registered with GitHub; never paste private credentials into chat.