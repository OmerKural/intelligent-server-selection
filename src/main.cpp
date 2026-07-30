#include <unistd.h>
#include <cstdio>
#include <cstring>

#include "ping_engine.h"
#include "ping_session.h"
#include "utils.h"
#include "server_pool.h"
#include "output.h"

#define DEFAULT_CANDIDATE_CNT 50
#define DEFAULT_PING_COUNT 10

void print_usage(const char* prog_name) {
    printf(
        "Usage: %s [OPTIONS]\n"
        "\n"
        "Measure network metrics (RTT, jitter, packet loss) against a pool of\n"
        "SpeedTest servers and rank them by score.\n"
        "\n"
        "Options:\n"
        "  -t              Test (ping) every server in the selected country and\n"
        "                  save the results to data/server_history/.\n"
        "  -r              Rank servers using existing history data and print\n"
        "                  the ranking to stdout.\n"
        "  -c <CC>         Two-letter ISO country code used to select the server\n"
        "                  list (default: TR). Example: TR, DE, US.\n"
        "  -n <count>      Number of ping packets sent per server (default: %d).\n"
        "                  Must be greater than 3.\n"
        "  -x <count>      Number of candidate servers to keep (default: %d).\n"
        "                  Range: 5-100.\n"
        "  -o [filename]   Save the ranking as JSON to output/<filename>.\n"
        "                  Defaults to \"ranking.json\" if no name is given.\n"
        "                  Requires -r.\n"
        "  -h              Show this help message and exit.\n"
        "\n"
        "Examples:\n"
        "  %s -t                            Test Turkish servers\n"
        "  %s -t -c DE                      Test German servers\n"
        "  %s -t -n 20                      Send 20 pings per server\n"
        "  %s -t -x 25                      Keep the best 25 candidates\n"
        "  %s -r -c US                      Rank U.S. servers from history\n"
        "  %s -t -r -c NL -o result.json    Test, rank, and save output/result.json\n",
        prog_name,
        DEFAULT_PING_COUNT,
        DEFAULT_CANDIDATE_CNT,
        prog_name,
        prog_name,
        prog_name,
        prog_name,
        prog_name,
        prog_name
    );
}

void test_servers(ServerPool& pool, std::string& cc, size_t candidate_cnt, size_t ping_cnt) {
    logger::clear_log();
    ICMPSocket sock;
    PingEngine ping(pool, sock, candidate_cnt, ping_cnt);

    steady_clock::time_point before = steady_clock::now();
    ping.run();
    steady_clock::time_point after = steady_clock::now();
    float elapsed = duration_cast<milliseconds>(after - before).count();
    std::cout << "Done in " << (elapsed / 1000) << " seconds.\n";

    std::vector<PingSession*> sessions = ping.move_candidates();
    std::cout << "\nTotal candidate count : " << sessions.size() << '\n';

    for (PingSession* session : sessions) {
        std::vector<PingResult> res = session->move_results();
        Server& s = session->get_server();
        s.save_record(cc);
        s.is_tested = true;
        s.is_selected = true;
        printer::print_ping_results(s, res);
        printer::print_statistics(s);
    }
}

void rank_servers(ServerPool& pool, const std::string& cc) {
    pool.load_history(cc);
    pool.rank();
    printer::print_ranking(pool);
}

void load_servers(ServerPool& pool, const std::string& cc) {
    pool.load_servers(cc);
    pool.load_history(cc);
}

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        }
    }

    std::string output_filename = "ranking.json";
    std::string country_code = "TR";
    int ping_interval_ms = 500;
    int ping_cnt = DEFAULT_PING_COUNT;
    size_t candidate_cnt = DEFAULT_CANDIDATE_CNT;

    bool do_test = false;
    bool do_rank = false;
    bool do_output = false;
    bool country_set = false;
    bool interval_set = false;

    int opt;
    while ((opt = getopt(argc, argv, "htrn:o:c:x:")) != -1) {
        switch (opt) {
        case 'h':
            print_usage(argv[0]);
            return EXIT_SUCCESS;
            break;
        case 't':
            do_test = true;
            break;
        case 'r':
            do_rank = true;
            break;
        case 'n':
        {
            int value = std::stoi(optarg);
            if (value <= 3) {
                throw std::runtime_error("Ping count must be grater than 3");
            }
            ping_cnt = value;
            break;
        }
        case 'i':
        {
            double value = std::stod(optarg);
            if (value < 0.05) {
                throw std::runtime_error("Interval can be set to minimum 0.05 s.");
            }
            ping_interval_ms = value * 1000;
            interval_set = true;
            break;
        }
        case 'o':
            if (std::strcmp(optarg, "") != 0) {
                output_filename = optarg;
            }
            do_output = true;
            break;
        case 'c':
            country_code = optarg;
            country_set = true;
            break;
        case 'x':
        {
            int value = std::stoi(optarg);
            if (!(value >= 5 && value <= 100)) {
                throw std::runtime_error("Candidate count can be between 5 and 100.");
            }
            candidate_cnt = value;
            break;
        }
        default:
            print_usage(argv[0]);
            exit(EXIT_FAILURE);
        }
    }

    if (interval_set && !do_test) {
        throw std::runtime_error("-i has no effect without -t (nothing is being tested).");
    }

    if (do_output && !do_rank) {
        throw std::runtime_error("-o requires -r (nothing to save without ranking first).");
    }

    if (!do_test && !do_rank && !do_output) {
        print_usage(argv[0]);
        return EXIT_SUCCESS;
    }

    ServerPool pool;
    if (country_set) {
        std::cout << "Using country code: " << country_code << std::endl;
    }
    else {
        std::cout << "No country code specified, using default: " << country_code << std::endl;
    }

    if (do_test) {
        load_servers(pool, country_code);
        test_servers(pool, country_code, candidate_cnt, ping_cnt);
    }
    if (do_rank) {
        rank_servers(pool, country_code);
    }
    if (do_output) {
        pool.save_ranking_output("output/" + output_filename);
    }

    return 0;
}
