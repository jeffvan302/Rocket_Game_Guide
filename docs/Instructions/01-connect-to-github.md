# Stage 01 · Connect to GitHub

**Goal** — Get a working copy of Rocket Game Guide. Learn how Git connects a folder on your computer to a repository on GitHub.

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

## 3. Start future sessions

Run `git status` first. If you have unfinished edits, save them in a commit or stash them before updating. From a clean `main` branch, run the following command to bring in published changes.

```powershell
git pull --ff-only
```

If Git reports that the histories have diverged, stop and review the local and remote commits before proceeding. The publishing steps for maintainers are in [Stage 02 · Set up the learning guide](02-set-up-the-guide.md).
