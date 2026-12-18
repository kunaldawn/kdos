#!/usr/bin/env python3
import os
import subprocess
import json
import time
import argparse
from concurrent.futures import ThreadPoolExecutor

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RESULTS_FILE = os.path.join(REPO_ROOT, "testing", "test_results.json")
LOGS_DIR = os.path.join(REPO_ROOT, "testing", "logs")

def get_ports():
    # Every port sits one shelf down, ports/core/<shelf>/<name>/, and is
    # named by its directory alone: a shelf is where a port is filed, and
    # handing one to `kpkg install` would ask for a package that does not
    # exist.
    ports = []
    core_dir = os.path.join(REPO_ROOT, "ports", "core")
    if not os.path.isdir(core_dir):
        return []
    for shelf in os.listdir(core_dir):
        shelf_dir = os.path.join(core_dir, shelf)
        if not os.path.isdir(shelf_dir):
            continue
        for entry in os.listdir(shelf_dir):
            if os.path.isfile(os.path.join(shelf_dir, entry, "kpkgbuild")):
                ports.append(entry)
    return sorted(ports)

def lib(*args, env=None):
    """Run a script/lib helper from the tree's root and return its output."""
    return subprocess.run([os.path.join(REPO_ROOT, "script", "lib", args[0]), *args[1:]],
                          cwd=REPO_ROOT, env=env, check=True, text=True,
                          stdout=subprocess.PIPE).stdout.strip()

def sdk_image():
    """The engine and the KDOS SDK image the ports are built in.

    The image is KDOS_SDK when set, else the one ports/sdk.idx pins, pulled
    the first time the engine does not hold it; script/lib/sdk.sh refuses a
    tree that pins none. The SDK carries kpkg and the build tools, and its
    package database is where `kpkg install` resolves dependencies from.
    """
    engine = os.environ.get("KDOS_ENGINE") or lib("engine.sh")
    env = dict(os.environ, KDOS_ENGINE=engine)
    lib("sdk.sh", "ensure", env=env)
    return engine, os.environ.get("KDOS_SDK") or lib("sdk.sh", "ref")

ENGINE = IMAGE = None

def test_package(pkg):
    print(f"[TESTING] {pkg}...")
    log_file = os.path.join(LOGS_DIR, f"{pkg}.log")

    # The recipe trees at the paths kpkg.conf's PORT_REPO names, read-only;
    # its work, package and source directories are each a fresh tmpfs, so no
    # run sees another's state.
    cmd = [
        ENGINE, "run", "--rm", "--pull=never", "--privileged",
        "-v", f"{REPO_ROOT}/ports/core:/ports/core:ro",
        "-v", f"{REPO_ROOT}/src:/ports/src:ro",
        "--tmpfs", "/var/cache/kpkg/work:exec,mode=1777",
        "--tmpfs", "/var/cache/kpkg/packages:exec,mode=1777",
        "--tmpfs", "/var/cache/kpkg/sources:exec,mode=1777",
        IMAGE,
        "kpkg", "install", "-f", pkg
    ]
    
    start_time = time.time()
    try:
        with open(log_file, "w") as lf:
            # We use /usr/bin/python3 -u to avoid buffering in print if needed, 
            # but here we just run kpkg (bash)
            proc = subprocess.run(cmd, stdout=lf, stderr=subprocess.STDOUT, text=True)
            exit_code = proc.returncode
    except Exception as e:
        exit_code = -1
        with open(log_file, "a") as lf:
            lf.write(f"\nINTERNAL ERROR: {e}\n")
            
    duration = time.time() - start_time
    status = "PASS" if exit_code == 0 else "FAIL"
    print(f"[{status}] {pkg} ({duration:.1f}s)")
    
    return {
        "package": pkg,
        "status": status,
        "exit_code": exit_code,
        "duration": duration,
        "log_path": os.path.relpath(log_file, REPO_ROOT)
    }

def main():
    parser = argparse.ArgumentParser(description="KDOS Package Test Runner")
    parser.add_argument("--package", help="Test a specific package")
    parser.add_argument("--parallel", type=int, default=1, help="Number of parallel tests")
    args = parser.parse_args()

    os.makedirs(LOGS_DIR, exist_ok=True)
    
    if args.package:
        pkgs = [args.package]
    else:
        pkgs = get_ports()
        
    if not pkgs:
        print("No packages found to test.")
        return

    global ENGINE, IMAGE
    try:
        ENGINE, IMAGE = sdk_image()
    except subprocess.CalledProcessError:
        raise SystemExit("test_runner: no KDOS SDK image to build in (see script/lib/sdk.sh)")

    print(f"Starting test run for {len(pkgs)} packages in {IMAGE}...")
    results = []
    
    with ThreadPoolExecutor(max_workers=args.parallel) as executor:
        futures = {executor.submit(test_package, pkg): pkg for pkg in pkgs}
        for future in futures:
            res = future.result()
            results.append(res)
            # Update summary after each result
            with open(RESULTS_FILE, "w") as f:
                json.dump(results, f, indent=2)
            
    print(f"\nTesting complete. Results saved to {RESULTS_FILE}")

if __name__ == "__main__":
    main()
