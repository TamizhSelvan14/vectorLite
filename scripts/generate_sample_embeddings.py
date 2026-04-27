#!/usr/bin/env python3
import json
import random
import math
import argparse

def generate_random_vector(dim):
    vec = [random.uniform(-1.0, 1.0) for _ in range(dim)]
    # Normalize
    norm = math.sqrt(sum(x*x for x in vec))
    if norm > 0:
        vec = [x / norm for x in vec]
    return vec

def main():
    parser = argparse.ArgumentParser(description="Generate synthetic JSON databases for VectorLite profiling.")
    parser.add_argument("--output", default="synthetic_data.json", help="Output JSON path")
    parser.add_argument("--records", type=int, default=1000, help="Number of records to generate")
    parser.add_argument("--dim", type=int, default=384, help="Embedding dimension")
    args = parser.parse_args()

    print(f"Generating {args.records} synthetic records (dimension {args.dim})...")

    records = []
    categories = ["database", "latency", "messaging", "deployment", "infrastructure", "security"]
    services = ["checkout", "billing", "gateway", "cache", "notification", "auth"]

    for i in range(args.records):
        cat = random.choice(categories)
        srv = random.choice(services)
        record = {
            "id": f"synthetic_runbook_{i}",
            "embedding": generate_random_vector(args.dim),
            "metadata": {
                "type": "runbook",
                "category": cat,
                "service": srv,
                "severity": random.choice(["P0", "P1", "P2"])
            },
            "text": f"This is a synthetic runbook for category {cat} and service {srv}. Steps to debug and rollback."
        }
        records.append(record)

    data = {
        "dimension": args.dim,
        "records": records
    }

    with open(args.output, "w") as f:
        json.dump(data, f, indent=4)

    print(f"Successfully wrote {args.records} records to {args.output}")

if __name__ == "__main__":
    main()
