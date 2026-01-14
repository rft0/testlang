import glob
import subprocess
import sys
import re

def run_test(path):
    print(f"Running {path}...", end="")
    
    # Read expected output
    expected = []
    with open(path, 'r') as f:
        for line in f:
            match = re.search(r'// expect: (.*)', line)
            if match:
                expected.append(match.group(1))
    
    # Run compiler
    try:
        result = subprocess.run(
            ['./bin/out', path], 
            capture_output=True, 
            text=True,
            timeout=5
        )
    except subprocess.TimeoutExpired:
        print(" TIMEOUT")
        return False
        
    if result.returncode != 0:
        print(" FAILED (Exit Code)")
        print(result.stderr)
        return False
        
    actual = [line for line in result.stdout.split('\n') if line]
    
    if actual == expected:
        print(" PASS")
        return True
    else:
        print(" FAILED")
        print("Expected:")
        for line in expected:
            print(f"  {line}")
        print("Actual:")
        for line in actual:
            print(f"  {line}")
        return False

def main():
    tests = glob.glob("tests/*.lang")
    failed = 0
    passed = 0
    
    for test in tests:
        if run_test(test):
            passed += 1
        else:
            failed += 1
            
    print(f"\n{passed} passed, {failed} failed.")
    if failed > 0:
        sys.exit(1)

if __name__ == "__main__":
    main()
