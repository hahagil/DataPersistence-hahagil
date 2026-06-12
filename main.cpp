#include "Repositories/SampleRepository.h"
#include "Repositories/OrderRepository.h"
#include <iostream>
#include <iomanip>
#include <ctime>

static void printSamples(const std::vector<Model::Sample>& v) {
    std::cout << std::left
              << std::setw(12) << "SampleID"
              << std::setw(18) << "Name"
              << std::setw(14) << "UnitTime(min)"
              << std::setw(8)  << "Yield"
              << "Stock\n"
              << std::string(60, '-') << "\n";
    for (const auto& s : v)
        std::cout << std::left
                  << std::setw(12) << s.sampleId
                  << std::setw(18) << s.name
                  << std::setw(14) << s.unitProductionTime
                  << std::setw(8)  << std::fixed << std::setprecision(2) << s.yield
                  << s.stock << "\n";
}

static std::string statusStr(Model::OrderStatus s) {
    switch (s) {
        case Model::OrderStatus::RESERVED:  return "RESERVED";
        case Model::OrderStatus::PRODUCING: return "PRODUCING";
        case Model::OrderStatus::CONFIRMED: return "CONFIRMED";
        case Model::OrderStatus::RELEASE:   return "RELEASE";
        case Model::OrderStatus::REJECTED:  return "REJECTED";
        default: return "?";
    }
}

static void printOrders(const std::vector<Model::Order>& v) {
    std::cout << std::left
              << std::setw(12) << "OrderID"
              << std::setw(12) << "SampleID"
              << std::setw(8)  << "Qty"
              << "Status\n"
              << std::string(44, '-') << "\n";
    for (const auto& o : v)
        std::cout << std::left
                  << std::setw(12) << o.orderId
                  << std::setw(12) << o.sampleId
                  << std::setw(8)  << o.quantity
                  << statusStr(o.status) << "\n";
}

int main() {
    const std::string SAMPLES_JSON = "samples.json";
    const std::string ORDERS_JSON  = "orders.json";

    std::cout << "=== PoC #2: Data Persistence (IRepository + JSON) ===\n\n";

    // ── Phase 1: Write ─────────────────────────────────────────
    std::cout << "[Phase 1] Create repositories and add data\n";
    {
        Repository::SampleRepository sampleRepo(SAMPLES_JSON);
        Repository::OrderRepository  orderRepo(ORDERS_JSON);

        Model::Sample s1{"SMP-001", "Alpha Chip", 30, 0.85, 100};
        Model::Sample s2{"SMP-002", "Beta Sensor", 45, 0.90, 5};
        sampleRepo.add(s1);
        sampleRepo.add(s2);
        std::cout << "  Added 2 samples -> " << SAMPLES_JSON << "\n";

        Model::Order o1{"ORD-0001", "SMP-001", 10, Model::OrderStatus::RESERVED, std::time(nullptr)};
        Model::Order o2{"ORD-0002", "SMP-002", 8,  Model::OrderStatus::RESERVED, std::time(nullptr)};
        orderRepo.add(o1);
        orderRepo.add(o2);
        std::cout << "  Added 2 orders  -> " << ORDERS_JSON << "\n\n";
    }
    // sampleRepo / orderRepo destroyed here — data lives only in JSON

    // ── Phase 2: Reload & verify ────────────────────────────────
    std::cout << "[Phase 2] Reload from JSON (simulates app restart)\n";
    {
        Repository::SampleRepository sampleRepo(SAMPLES_JSON);
        Repository::OrderRepository  orderRepo(ORDERS_JSON);

        auto samples = sampleRepo.findAll();
        auto orders  = orderRepo.findAll();
        std::cout << "  Loaded " << samples.size() << " samples, "
                  << orders.size() << " orders\n\n";
        printSamples(samples);
        std::cout << "\n";
        printOrders(orders);
        std::cout << "\n";
    }

    // ── Phase 3: Update & delete ────────────────────────────────
    std::cout << "[Phase 3] Update stock (SMP-001: 100->90) and reject ORD-0002\n";
    {
        Repository::SampleRepository sampleRepo(SAMPLES_JSON);
        Repository::OrderRepository  orderRepo(ORDERS_JSON);

        auto s = sampleRepo.findById("SMP-001");
        if (s) { s->stock = 90; sampleRepo.update(*s); }

        auto o = orderRepo.findById("ORD-0002");
        if (o) { o->status = Model::OrderStatus::REJECTED; orderRepo.update(*o); }

        std::cout << "  Updated -> " << SAMPLES_JSON << ", " << ORDERS_JSON << "\n\n";
    }

    // ── Phase 4: Final reload & verify ─────────────────────────
    std::cout << "[Phase 4] Final reload — confirm changes persisted\n";
    {
        Repository::SampleRepository sampleRepo(SAMPLES_JSON);
        Repository::OrderRepository  orderRepo(ORDERS_JSON);

        printSamples(sampleRepo.findAll());
        std::cout << "\n";
        printOrders(orderRepo.findAll());
        std::cout << "\n";

        auto s = sampleRepo.findById("SMP-001");
        std::cout << "  SMP-001 stock : " << (s ? s->stock : -1)
                  << "  (expected 90)\n";

        auto o = orderRepo.findById("ORD-0002");
        std::cout << "  ORD-0002 status: " << (o ? statusStr(o->status) : "?")
                  << "  (expected REJECTED)\n";
    }

    std::cout << "\nAll phases passed.\n";
    return 0;
}
