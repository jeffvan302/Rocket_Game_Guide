# Maintaining the Rocket Game Guide

This optional note describes how we organized the [project log](README.md) for this repository. You can use the [six stages](../README.md) in your own project without creating these folders.

**Goal** — Turn a request into a lesson another person can repeat. You'll use folders to organize files and Markdown links to connect them.

**You'll need** the [Stage 1](01-connect-to-github.md) checkout, PowerShell, and a text editor. Run commands from the project root, the folder containing `.git`.

## 1. Check the folder structure

If you cloned the published guide, the files are already there. To recreate the folders in a new project, run the following command.

```powershell
New-Item -ItemType Directory -Path docs/Instructions -Force
```

Create or inspect these plain-text Markdown files in your editor.

```text
docs/
  README.md
  Instructions/
    README.md
    01-connect-to-github.md
    maintaining-the-guide.md
```

## 2. Record a request

1. In [the instruction log](README.md), give the request the next three-digit number. List each requested outcome separately.
2. Link it to an existing walkthrough or create a walkthrough in this folder. Use the existing stage number for a stage lesson and a descriptive name such as `iteration-2-testing.md` for a feature cycle.
3. In the walkthrough, explain one concept, list prerequisites, and give the steps in the order a beginner should perform them. Include the working folder, commands or code, expected result, and a way to diagnose a common mistake.
4. Update the [stage overview](../README.md). Keep untested ideas in the proposed section until there's a working lesson.

For a machine learning lesson, also record where the data came from, what the model sees and predicts, how you separate training and test examples, and how you measure success. Include tool versions, settings, and any random seed so another learner can repeat the experiment.

## 3. Test the guide

Open `docs/README.md` in a Markdown preview. Follow the link to the numbered instructions, open entry 002's walkthrough, then follow its link back to the stage overview.

**Checkpoint** — You should arrive back at the overview. If a link fails, check the capitalization and its starting folder. For example, `[Stage overview](../README.md)` goes up one folder from `docs/Instructions/` to `docs/`.

## 4. Publish completed changes

Learners can finish at the checkpoint. Maintainers with write access can publish the guide after checking the changes. These commands cover the guide files.

```powershell
git add -- docs/README.md docs/Instructions/
git diff --cached
```

Review the staged changes. If they contain only the intended updates, commit and publish them. Choose a message that describes the actual change.

```powershell
git commit -m "Document project setup and the learning path"
git push -u origin main
git status --short --branch
```

After a successful push, expect `## main...origin/main` with no ahead or behind count. If a push is rejected, check your write access and whether someone else updated the branch before retrying.
