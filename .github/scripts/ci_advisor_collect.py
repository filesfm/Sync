#!/usr/bin/env python3
import argparse
import json
import os
import re
import subprocess
import sys
from datetime import datetime

LOG_LINES_PER_JOB = 300
MAX_LOG_BYTES = 150_000
SLOW_STEP_SECONDS = 10
ANSI_RE = re.compile(r"\x1b\[[0-9;?]*[ -/]*[@-~]")
REDACTIONS = [
    (re.compile(r"gh[pousr]_[A-Za-z0-9]{20,}"), "[REDACTED-GITHUB-TOKEN]"),
    (re.compile(r"github_pat_[A-Za-z0-9_]{20,}"), "[REDACTED-GITHUB-TOKEN]"),
    (re.compile(r"sk-ant-[A-Za-z0-9_-]{10,}"), "[REDACTED-ANTHROPIC-KEY]"),
    (re.compile(r"AKIA[0-9A-Z]{16}"), "[REDACTED-AWS-KEY]"),
    (re.compile(r"(?i)(password|passwd|secret|token|apikey|api_key)(\s*[:=]\s*)\S+"), r"\1\2[REDACTED]"),
]


def gh(repo, *args):
    result = subprocess.run(
        ["gh", *args, "-R", repo],
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 0:
        sys.exit(f"gh {' '.join(args)} failed: {result.stderr.strip()}")
    return result.stdout


def redact(text):
    for pattern, replacement in REDACTIONS:
        text = pattern.sub(replacement, text)
    return text


def parse_time(value):
    if not value:
        return None
    return datetime.fromisoformat(value.replace("Z", "+00:00"))


def duration_seconds(start, end):
    a, b = parse_time(start), parse_time(end)
    if a is None or b is None:
        return None
    return int((b - a).total_seconds())


def resolve_run(repo, run_id):
    if run_id:
        run = json.loads(
            gh(repo, "run", "view", run_id, "--json", "databaseId,workflowName,event,headBranch,conclusion,url")
        )
    else:
        runs = json.loads(
            gh(repo, "run", "list", "--workflow", "CI", "--branch", "main", "--status", "completed",
               "--limit", "1", "--json", "databaseId,workflowName,event,headBranch,conclusion,url")
        )
        if not runs:
            sys.exit("No completed CI run found on main.")
        run = runs[0]
    if run["workflowName"] != "CI":
        sys.exit(f"Run {run['databaseId']} belongs to '{run['workflowName']}', not CI.")
    if run["event"] != "push":
        sys.exit(f"Run {run['databaseId']} was triggered by '{run['event']}'. Only push runs are analyzed.")
    return run


def timing_table(jobs):
    lines = ["| Job | Step | Result | Seconds |", "| --- | --- | --- | --- |"]
    for job in jobs:
        lines.append(
            f"| {job['name']} | (job) | {job.get('conclusion') or '-'} | "
            f"{duration_seconds(job.get('startedAt'), job.get('completedAt')) or '-'} |"
        )
        for step in job.get("steps") or []:
            seconds = duration_seconds(step.get("startedAt"), step.get("completedAt")) or 0
            failed = step.get("conclusion") == "failure"
            if failed or seconds >= SLOW_STEP_SECONDS:
                lines.append(f"| {job['name']} | {step['name']} | {step.get('conclusion') or '-'} | {seconds} |")
    return "\n".join(lines)


def failed_logs(repo, run_id):
    raw = gh(repo, "run", "view", str(run_id), "--log-failed")
    per_job = {}
    for line in raw.splitlines():
        parts = line.split("\t", 2)
        if len(parts) != 3:
            continue
        job, step, message = parts
        message = ANSI_RE.sub("", message)
        per_job.setdefault((job, step), []).append(message)
    sections = []
    for (job, step), messages in per_job.items():
        tail = messages[-LOG_LINES_PER_JOB:]
        body = redact("\n".join(tail))
        sections.append(f"### Failed step: {job} / {step}\n\n```text\n{body}\n```\n")
    return "\n".join(sections)


def build_input(repo, run):
    jobs = json.loads(gh(repo, "run", "view", str(run["databaseId"]), "--json", "jobs")).get("jobs", [])
    text = (
        f"# CI run {run['databaseId']}\n\n"
        f"URL: {run['url']}\n"
        f"Branch: {run['headBranch']}\n"
        f"Conclusion: {run['conclusion']}\n\n"
        "## Timings\n\n"
        f"{timing_table(jobs)}\n\n"
        "## Failed step logs\n\n"
    )
    logs = failed_logs(repo, run["databaseId"]) if run["conclusion"] == "failure" else ""
    if not logs:
        logs = "No failed steps.\n"
    encoded = logs.encode("utf-8")
    if len(encoded) > MAX_LOG_BYTES:
        logs = "[logs truncated to the last part]\n" + encoded[-MAX_LOG_BYTES:].decode("utf-8", errors="ignore")
    return text + logs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo", required=True)
    parser.add_argument("--run-id", default="")
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    run = resolve_run(args.repo, args.run_id.strip())
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as handle:
        handle.write(build_input(args.repo, run))
    print(f"Wrote {args.out} for CI run {run['databaseId']} ({run['conclusion']}).")


if __name__ == "__main__":
    main()
