#sh scripts/build.sh Debug console
sh scripts/build.sh
cd build/bin
./blueprints-example_d.exe --graph=./BlueprintsGraph.json --run --headless --log-level=info --max-steps=1000

