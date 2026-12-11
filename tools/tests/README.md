# Tests

- `clap_test.cpp` – a minimal CLAP host: parameters, all 16 distortions at 100 % (finite output, level against the
  dry signal), a Link chain and the state round trip, at 44.1 / 48 / 96 kHz.
  `g++ -std=c++17 -I<clap>/include clap_test.cpp -ldl -o clap_test && ./clap_test "dist/linux-clap/Fatal Error.clap"`
- The MPC build is tested with the SDK's host simulator: `.sdk-tools/host_sim <native build> test`.
