#!/bin/bash
cd "$(dirname "$0")/repo"; CORES=2 bash Tests/run.sh > ../run.txt 2>&1; echo "exit $?" >> ../run.txt
