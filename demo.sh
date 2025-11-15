#!/bin/bash

echo "======================================"
echo "SpecterCC Compiler Demonstration"
echo "======================================"
echo

cd "$(dirname "$0")"

if [ ! -f build/spectercc ]; then
    echo "Building compiler..."
    mkdir -p build
    cd build
    cmake ..
    make -j$(nproc)
    cd ..
    echo
fi

for example in examples/*.spc; do
    name=$(basename "$example" .spc)
    echo "--- Compiling: $name ---"
    echo "Source:"
    cat "$example"
    echo
    
    echo "Compiling to executable..."
    ./build/spectercc "$example" -o "/tmp/$name"
    
    echo "Executing..."
    "/tmp/$name"
    result=$?
    echo "Program returned: $result"
    echo "======================================"
    echo
done

echo "Demonstration complete!"
