# Stage 1 · Connect to GitHub

**Before you write code**, give your coding assistant the [version control mandate](../README.md#stage-1--connect-to-github). If you're working on your own, follow the same routine yourself.

Git records each saved revision as a *commit* on your computer. A *push* copies commits to a service such as GitHub. Imagine the rocket lands correctly, then a change to the engine makes it crash. If you committed the working version, you can go back and compare the two. If you also pushed it, you can retrieve it on another computer.

**Choose who can see your code.** For your own project, create a private repository if you want to control access. You can invite a teammate without making the code public. Choose a public repository if you want anyone to be able to read it. The commands below use the guide's repository for practice. To publish your own work, use a repository you have permission to write to.

**You'll need** Git, a terminal such as PowerShell, and read access to the project. Run `git --version` to check that Git is installed. You should see a version number.

## 1. Get the project

Open a terminal in the parent folder where you want to keep the project. If you already have a clone, open its folder and skip to step 2.

```powershell
git clone https://github.com/jeffvan302/Rocket_Game_Guide.git
Set-Location Rocket_Game_Guide
```

The original setup started with an empty folder and an empty GitHub repository. We ran `git clone https://github.com/jeffvan302/Rocket_Game_Guide.git .` inside that folder. The dot means “use the current folder.” A new clone today includes the files published since then.

## 2. Check the connection

```powershell
git remote -v
git status --short --branch
```

Git calls the GitHub copy a *remote* and gives it the local name `origin`. A *branch* is a line of development. This project uses `main`.

**Checkpoint** — For a fresh clone, both `origin` lines should point to `https://github.com/jeffvan302/Rocket_Game_Guide.git`. The status line should read `## main...origin/main` with no changed files below it. If the URL differs, check that you're in the correct folder before making changes.

## 3. Revisit an earlier version

Try this in a clean clone of the guide on `main`. Run the first command to list recent commits. Each short code on the left identifies a saved revision.

```powershell
git log --oneline -5
git switch -c review-first-guide 8980b86
```

The second command creates a separate branch called `review-first-guide` at the guide's first commit. Open `docs/README.md`. The original guide starts with the project introduction and goes straight to the numbered instructions. The new mandate section is missing. Your latest work is still on `main`.

After looking around, leave the files unchanged and switch back.

```powershell
git switch main
```

**Checkpoint** — Reopen `docs/README.md` and find the mandate again. If you repeat this exercise, use `git switch review-first-guide` to reopen the existing branch. In your own project, choose the commit ID of a known working version from your own history.

## 4. Continue on another computer

On the first computer, check your work, commit your changes, and push them to your repository. The [optional maintainer notes](maintaining-the-guide.md#4-publish-completed-changes) show how to publish documentation changes. A file saved only on your first computer won't appear on the second one.

On the second computer, install Git and sign in with an account that has access if the repository is private. For a first visit, follow steps 1 and 2 using your repository's URL and folder name. If you already have a clone, update it as follows.

Run `git status` first. If you have unfinished edits, save them in a commit or stash them before updating. From a clean `main` branch, run the following command to bring in published changes.

```powershell
git pull --ff-only
```

If Git reports that the histories have diverged, stop and review the local and remote commits before proceeding.

**Checkpoint** — Run `git log -1 --oneline` on both computers on `main`. If no one has pushed another change, the latest commit ID and message should match.

[Six-stage guide](../README.md) · [Orbit example](six-stages-in-practice.md) · [Stage 2 · Define requirements](02-requirements.md)
