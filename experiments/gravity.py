"""Reproduce the mixed-gravity comparison. Run from the repository root."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import csv
import json
import math
import random
import re
import subprocess

LAYOUTS = {
    "dense": "8:relu,40:relu,8:relu",
    "original": "conv:4:3:relu,max:2,16:tanh",
    "max": "conv:4:3:relu,max:2,24:relu,8:tanh",
    "avg": "conv:4:3:relu,avg:2,24:relu,8:tanh",
    "full": "conv:4:3:relu,24:relu,8:tanh",
}
SEEDS = (7, 17, 27)
POOL = "6.8,8,9.5"
OUT = Path("build/gravity")
EXE = Path("dist/Orbit/Orbit.exe")


def train(job):
    name, seed, warm, games, generations = job
    prefix = "warm-" if warm else ("" if games == 24 and generations == 150 else f"{games}x{generations}-")
    path = OUT / (prefix + f"{name}-{seed}")
    args = [EXE, "headless-train", "--multi", "true", "--pool", POOL,
            "--seed", str(seed), "--architecture", LAYOUTS[name],
            "--games", str(games), "--generations", str(generations), "--save", path.with_suffix(".orbit")]
    result = ""
    if warm:
        first = args.copy()
        first[first.index("--multi")+1] = "false"
        first[first.index("--generations")+1] = "80"
        initial = OUT / f"initial-{name}-{seed}.orbit"
        first[-1] = initial
        result = subprocess.check_output(first, text=True)
        args[args.index("--generations")+1] = "70"
        args.extend(["--load", initial])
    result += subprocess.check_output(args, text=True)
    path.with_suffix(".log").write_text(result)
    print(path.name, result.splitlines()[-1], flush=True)


def measure(exe, output):
    """Evaluate frozen controllers. Keep these 64 starts separate from the final holdout."""
    with output.open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(["run", "training_ms", "gravity", "starts", "current", "best"])
        for path in sorted(OUT.glob("*.log")):
            if int(path.stem.split("-")[-1]) not in SEEDS:
                continue
            elapsed = 0
            previous = 0
            # A resumed run starts a new clock at generation 81.
            for generation, ms in re.findall(r"CPU generation (\d+) (\d+)ms", path.read_text()):
                if generation == "81" and path.name.startswith("warm-"):
                    elapsed += int(previous)
                previous = ms
            elapsed += int(previous)
            args = [exe, "gravity-check", "--load", path.with_suffix(".orbit"),
                    "--pool", "6.8,7.4,8,8.75,9.5"]
            rows = json.loads(subprocess.check_output(args))
            for r in rows:
                writer.writerow([path.stem, elapsed, r["gravity"], r["flights"], r["current"], r["best"]])
            print(path.stem, [r["current"] for r in rows], [r["best"] for r in rows], flush=True)


def retention_trials():
    """Continue two separate copies and check generalization with a new training seed."""
    for name, options in [("single", ["--multi", "false", "--gravity", "10.5"]),
                          ("mixed", ["--multi", "true", "--pool", POOL + ",10.5"])]:
        subprocess.run([EXE, "headless-train", "--load", "examples/Gravity-CNN.orbit",
                        "--generations", "40", "--save", f"build/{name}.orbit", *options], check=True)
    train(("avg", 37, True, 24, 150))
    subprocess.run([EXE, "headless-train", "--load", OUT / "warm-avg-37.orbit",
                    "--generations", "150", "--save", "build/longer.orbit"], check=True)


def holdout(output):
    rng = random.Random(70921)
    starts = Path("build/gravity-starts.csv")
    with starts.open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        for _ in range(256):
            writer.writerow([rng.uniform(-44, 44), rng.uniform(78, 130), rng.uniform(-3, 3),
                             rng.uniform(-2.5, -.4), math.radians(rng.uniform(-38, 38))])
    with output.open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(["run", "gravity", "starts", "current", "best"])
        for path in [Path("examples/Gravity-CNN.orbit"), OUT / "warm-avg-37.orbit",
                     Path("build/single.orbit"), Path("build/mixed.orbit"), Path("build/longer.orbit")]:
            args = [EXE, "gravity-check", "--load", path, "--evaluate", starts,
                    "--pool", "5,6,6.8,7.4,8,8.75,9.5,10.5,11,12"]
            rows = json.loads(subprocess.check_output(args))
            for r in rows:
                writer.writerow([path.stem, r["gravity"], r["flights"], r["current"], r["best"]])
            print(path.stem, [r["current"] for r in rows], [r["best"] for r in rows], flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=1)
    parser.add_argument("--games", type=int, default=24)
    parser.add_argument("--generations", type=int, default=150)
    parser.add_argument("--warm", action="store_true")
    parser.add_argument("--layouts", nargs="+", choices=LAYOUTS, default=list(LAYOUTS))
    parser.add_argument("--measure", type=Path, help="Write a CSV from existing training runs")
    parser.add_argument("--exe", type=Path, default=EXE)
    parser.add_argument("--retention", action="store_true")
    parser.add_argument("--holdout", type=Path)
    options = parser.parse_args()
    EXE = options.exe
    if options.measure:
        measure(EXE, options.measure)
        raise SystemExit
    if options.warm and (options.games, options.generations) != (24, 150):
        parser.error("Warm trials use 24 flights and 150 generations")
    OUT.mkdir(parents=True, exist_ok=True)
    if options.retention:
        retention_trials()
        raise SystemExit
    if options.holdout:
        holdout(options.holdout)
        raise SystemExit
    with ThreadPoolExecutor(options.jobs) as workers:
        jobs = [(name, seed, options.warm, options.games, options.generations)
                for seed in SEEDS for name in options.layouts]
        list(workers.map(train, jobs))
