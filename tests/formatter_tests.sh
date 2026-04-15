#!/bin/bash
# Generic formatter test suite.
# Tests that encoded binary BASIC files decode and format correctly.
# Covers QB45, PDS71, GW-BASIC, VBDOS1, and any other binary format.

set -e

ROOT_DIR=$(cd "$(dirname "$0")/.." && pwd)
COMPILER=${1:-./qbc}
RESULTS_DIR="$ROOT_DIR/tests/results/formatter"

mkdir -p "$RESULTS_DIR"

if [ ! -x "$COMPILER" ]; then
    echo "ERROR: compiler not found: $COMPILER" >&2
    exit 1
fi

test_count=0
pass_count=0
fail_count=0

# Discover all formats under encoded/
for format_dir in "$ROOT_DIR/tests/qbasic_testcases/special/encoded"/*; do
    if [ ! -d "$format_dir" ]; then
        continue
    fi
    
    format=$(basename "$format_dir")
    ascii_base_dir="$ROOT_DIR/tests/qbasic_testcases/special/ascii/$format"
    
    if [ ! -d "$ascii_base_dir" ]; then
        echo "WARNING: No ASCII reference directory for format: $format" >&2
        continue
    fi
    
    # Process each encoded file in this format
    for encoded_file in "$format_dir"/*.BAS; do
        if [ ! -f "$encoded_file" ]; then
            continue
        fi
        
        test_name=$(basename "$encoded_file" .BAS)
        ascii_file="$ascii_base_dir/$test_name.BAS"
        output_file="$RESULTS_DIR/${format}_${test_name}-format.bas"
        result_file="$RESULTS_DIR/${format}_${test_name}_result.txt"
        
        # Skip if no reference ASCII file exists (test data may be incomplete).
        if [ ! -f "$ascii_file" ]; then
            echo "SKIP: $format/$test_name (no reference ASCII file)"
            continue
        fi
        
        test_count=$((test_count + 1))
        
        # Run the formatter.
        if ! "$COMPILER" -q -y "$encoded_file" -o "$output_file" > "$result_file" 2>&1; then
            echo "FAIL: $format/$test_name (compiler error)"
            cat "$result_file"
            fail_count=$((fail_count + 1))
            continue
        fi
        
        # Compare to reference.
        if cmp -s "$output_file" "$ascii_file"; then
            echo "PASS: $format/$test_name"
            pass_count=$((pass_count + 1))
        else
            echo "FAIL: $format/$test_name (output mismatch)"
            {
                echo "=== Expected vs Actual ==="
                diff -u "$ascii_file" "$output_file" | head -40
            } > "$result_file"
            cat "$result_file"
            fail_count=$((fail_count + 1))
        fi
    done
done

echo ""
echo "Summary: $pass_count/$test_count passed"

if [ $fail_count -gt 0 ]; then
    exit 1
fi
