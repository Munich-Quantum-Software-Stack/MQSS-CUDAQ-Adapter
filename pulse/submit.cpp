// Author: Jorge Echavarria
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Explicit static CUDA-Q Pulse portal adapter. Separate from gate targets.
#include "mqss/client.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <thread>

int main(int argc, char **argv) {
  try {
    if (argc != 4) {
      throw std::runtime_error(
          "usage: mqss-pulse-submit URL RESOURCE MODULE.mlir");
    }
    const char *token = std::getenv("GTC27_PORTAL_TOKEN");
    if (token == nullptr || *token == '\0') {
      throw std::runtime_error("GTC27_PORTAL_TOKEN is required");
    }
    std::ifstream input(argv[3]);
    if (!input) {
      throw std::runtime_error("cannot open lowered MLIR");
    }
    std::string source{std::istreambuf_iterator<char>(input), {}};
    if (source.empty() || source.size() > 65536) {
      throw std::runtime_error("unsupported pulse module size");
    }
    // Explicitly request compilation of the MLIR, not a gate or native job.
    mqss::client::MQSSClient client(token, argv[1], false);
    mqss::client::CircuitJobRequest request(source, "cudaq-pulse", argv[2], 16,
                                            false, false);
    auto start = std::chrono::steady_clock::now();
    auto id = client.submitJob(request);
    if (!id) {
      throw std::runtime_error("portal rejected pulse submission");
    }
    auto submitted = std::chrono::steady_clock::now();
    // Poll status; never resubmit on timeout or uncertain execution.
    const auto deadline = submitted + std::chrono::seconds(90);
    while (std::chrono::steady_clock::now() < deadline) {
      const auto status = client.getJobStatus(request);
      if (status == "COMPLETED") {
        auto result = client.getJobResult(request);
        if (!result) {
          throw std::runtime_error("completed job has no result");
        }
        auto finish = std::chrono::steady_clock::now();
        nlohmann::json report{
            {"job_id", *id},
            {"counts", result->getResults()},
            {"submit_ms",
             std::chrono::duration<double, std::milli>(submitted - start)
                 .count()},
            {"roundtrip_ms",
             std::chrono::duration<double, std::milli>(finish - start)
                 .count()}};
        std::cout << report.dump() << '\n';
        return 0;
      }
      if (status == "CANCELLED") {
        throw std::runtime_error("pulse job cancelled: " + *id);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    throw std::runtime_error(
        "pulse job timed out; do not retry without reconciliation: " + *id);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
