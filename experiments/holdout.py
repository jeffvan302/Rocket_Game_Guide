"""Generate 256 independent tests spanning the whole start range, including central starts."""
import csv
import random
import math

r = random.Random(42901)
with open("build/holdout.csv", "w", newline="") as output:
    writer = csv.writer(output)
    for i in range(256):
        writer.writerow([r.uniform(-44,44), r.uniform(78,130), r.uniform(-3,3),
                         r.uniform(-2.5,-.4), math.radians(r.uniform(-38,38))])
