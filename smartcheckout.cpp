/*
 * ============================================================
 *   SMARTCHECKOUT — Smart Queue Management System
 *   DSA Concepts: Min-Heap (scratch), Queue (STL), Greedy
 * ============================================================
 */

#include <iostream>
#include <queue>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <algorithm>

// ============================================================
//  CONSTANTS
// ============================================================
const int AVG_SERVICE_TIME   = 45;   // seconds per customer
const int EXPRESS_THRESHOLD  = 10;   // items <= 10 → express
const int NUM_COUNTERS       = 6;

// ============================================================
//  STRUCT: Customer
// ============================================================
struct Customer {
    int id;
    int items;

    Customer() : id(0), items(0) {}
    Customer(int id, int items) : id(id), items(items) {}
};

// ============================================================
//  CLASS: Counter
//  Each counter holds a FIFO Queue of customers
// ============================================================
class Counter {
public:
    int         id;
    std::string name;
    bool        isExpress;
    bool        isOpen;
    std::queue<Customer> waitQueue;   // STL queue → FIFO
    bool        isBusy;
    int         totalServed;

    Counter() : id(0), name(""), isExpress(false),
                isOpen(true), isBusy(false), totalServed(0) {}

    Counter(int id, const std::string& name, bool express = false)
        : id(id), name(name), isExpress(express),
          isOpen(true), isBusy(false), totalServed(0) {}

    // Load = people waiting + 1 if currently serving
    int loadScore() const {
        return (int)waitQueue.size() + (isBusy ? 1 : 0);
    }

    int estimatedWait() const {
        return loadScore() * AVG_SERVICE_TIME;
    }
};

// ============================================================
//  CLASS: MinHeap  (built from scratch, no STL priority_queue)
//  Stores Counter pointers, ordered by loadScore (min on top)
// ============================================================
class MinHeap {
    std::vector<Counter*> heap;

    // Move node up until heap property restored
    void bubbleUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (heap[i]->loadScore() < heap[parent]->loadScore()) {
                std::swap(heap[i], heap[parent]);
                i = parent;
            } else {
                break;
            }
        }
    }

    // Move node down until heap property restored
    void sinkDown(int i) {
        int n = (int)heap.size();
        while (true) {
            int smallest = i;
            int left     = 2 * i + 1;
            int right    = 2 * i + 2;

            if (left  < n && heap[left]->loadScore()  < heap[smallest]->loadScore())
                smallest = left;
            if (right < n && heap[right]->loadScore() < heap[smallest]->loadScore())
                smallest = right;

            if (smallest != i) {
                std::swap(heap[i], heap[smallest]);
                i = smallest;
            } else {
                break;
            }
        }
    }

public:
    void push(Counter* c) {
        heap.push_back(c);
        bubbleUp((int)heap.size() - 1);   // O(log n)
    }

    Counter* pop() {
        if (heap.empty()) return nullptr;
        Counter* top = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) sinkDown(0);   // O(log n)
        return top;
    }

    Counter* peek() const {
        return heap.empty() ? nullptr : heap[0];
    }

    bool  empty() const { return heap.empty(); }
    int   size()  const { return (int)heap.size(); }

    // Print sorted snapshot of heap for visualization
    void printState() const {
        std::vector<Counter*> sorted = heap;
        std::sort(sorted.begin(), sorted.end(),
            [](Counter* a, Counter* b) {
                return a->loadScore() < b->loadScore();
            });

        std::cout << "\n  Min-Heap State (lowest load = top):\n";
        std::cout << "  " << std::string(46, '-') << "\n";
        for (int i = 0; i < (int)sorted.size(); i++) {
            std::cout << "  [" << (i == 0 ? "TOP" : std::to_string(i+1) + "  ")
                      << "] " << std::left << std::setw(14) << sorted[i]->name
                      << " | load=" << sorted[i]->loadScore()
                      << " | queue=" << sorted[i]->waitQueue.size()
                      << (sorted[i]->isExpress ? " | EXPRESS" : "")
                      << "\n";
        }
        std::cout << "  " << std::string(46, '-') << "\n";
    }
};

// ============================================================
//  CLASS: SmartCheckout — main system
// ============================================================
class SmartCheckout {
    Counter counters[NUM_COUNTERS];
    int     nextCustomerId;
    int     totalServed;

    void log(const std::string& msg) {
        std::cout << "  >> " << msg << "\n";
    }

    // --------------------------------------------------------
    //  CORE GREEDY ASSIGNMENT using Min-Heap
    //  Time: O(n log n) to build heap, O(1) to get best counter
    // --------------------------------------------------------
    void assignCustomer(Customer& cust) {
        bool express = (cust.items <= EXPRESS_THRESHOLD);
        MinHeap heap;

        // Step 1: If express, try express counters first
        if (express) {
            for (int i = 0; i < NUM_COUNTERS; i++) {
                if (counters[i].isOpen && counters[i].isExpress)
                    heap.push(&counters[i]);
            }
        }

        // Step 2: Fallback → all open counters
        if (heap.empty()) {
            for (int i = 0; i < NUM_COUNTERS; i++) {
                if (counters[i].isOpen)
                    heap.push(&counters[i]);
            }
        }

        if (heap.empty()) {
            log("Customer #" + std::to_string(cust.id) +
                " UNASSIGNED — all counters closed!");
            return;
        }

        // Step 3: Greedy pick — minimum load counter (heap top)
        Counter* best = heap.peek();

        std::string tag = express ? " [EXPRESS]" : "";
        log("Customer #" + std::to_string(cust.id) +
            " (" + std::to_string(cust.items) + " items" + tag + ")" +
            "  ->  " + best->name +
            "  | queue: " + std::to_string(best->waitQueue.size()) +
            "  | est. wait: " + std::to_string(best->estimatedWait()) + "s");

        // Push customer into that counter's FIFO queue
        best->waitQueue.push(cust);
        best->isBusy = true;
    }

    // --------------------------------------------------------
    //  SERVICE TICK — each counter processes its front customer
    // --------------------------------------------------------
    void processTick() {
        std::cout << "\n  -- SERVICE TICK --\n";
        for (int i = 0; i < NUM_COUNTERS; i++) {
            if (!counters[i].waitQueue.empty()) {
                Customer done = counters[i].waitQueue.front();
                counters[i].waitQueue.pop();     // FIFO dequeue
                counters[i].totalServed++;
                totalServed++;
                counters[i].isBusy = !counters[i].waitQueue.empty();
                log(counters[i].name + " served Customer #" +
                    std::to_string(done.id) +
                    " (" + std::to_string(done.items) + " items)");
            } else {
                counters[i].isBusy = false;
            }
        }
    }

public:
    SmartCheckout() : nextCustomerId(1), totalServed(0) {
        counters[0] = Counter(0, "Counter A");
        counters[1] = Counter(1, "Counter B");
        counters[2] = Counter(2, "Counter C");
        counters[3] = Counter(3, "Counter D");
        counters[4] = Counter(4, "Express Lane", true);
        counters[5] = Counter(5, "Counter F");
    }

    // --------------------------------------------------------
    //  DASHBOARD
    // --------------------------------------------------------
    void printDashboard() const {
        std::cout << "\n";
        std::cout << "  +-------------------------------------------------------+\n";
        std::cout << "  |            SMARTCHECKOUT  DASHBOARD                   |\n";
        std::cout << "  +-------------------------------------------------------+\n";
        std::cout << "  | Counter        | Status | Queue | Est.Wait | Served   |\n";
        std::cout << "  +-------------------------------------------------------+\n";
        for (int i = 0; i < NUM_COUNTERS; i++) {
            const Counter& c = counters[i];
            std::string status = !c.isOpen ? "CLOSED" : (c.isBusy ? "BUSY  " : "IDLE  ");
            std::cout << "  | " << std::left << std::setw(14) << c.name
                      << " | " << status
                      << " | " << std::setw(5) << c.waitQueue.size()
                      << " | " << std::setw(8) << c.estimatedWait()
                      << " | " << std::setw(8) << c.totalServed << "|\n";
        }
        std::cout << "  +-------------------------------------------------------+\n";
        std::cout << "  Total customers served: " << totalServed << "\n\n";
    }

    // --------------------------------------------------------
    //  INTERACTIVE MENU
    // --------------------------------------------------------
    void menu() {
        srand((unsigned)time(nullptr));
        int choice;

        std::cout << "\n";
        std::cout << "  =============================================\n";
        std::cout << "        SMARTCHECKOUT — Queue System\n";
        std::cout << "     DSA: Min-Heap | Queue | Greedy\n";
        std::cout << "  =============================================\n";

        while (true) {
            std::cout << "\n  [1] Add customer (manual items)\n";
            std::cout << "  [2] Add customer (random items)\n";
            std::cout << "  [3] Add 5 customers at once (random)\n";
            std::cout << "  [4] Process service tick\n";
            std::cout << "  [5] Show dashboard\n";
            std::cout << "  [6] Show heap state\n";
            std::cout << "  [7] Toggle counter open/close\n";
            std::cout << "  [8] Run full demo (auto simulate)\n";
            std::cout << "  [0] Exit\n";
            std::cout << "\n  Choice: ";
            std::cin >> choice;

            if (choice == 0) {
                std::cout << "\n  Goodbye!\n\n";
                break;
            }

            switch (choice) {
                case 1: {
                    int items;
                    std::cout << "  Items: ";
                    std::cin >> items;
                    Customer c(nextCustomerId++, items);
                    std::cout << "\n";
                    assignCustomer(c);
                    break;
                }
                case 2: {
                    int items = rand() % 30 + 1;
                    Customer c(nextCustomerId++, items);
                    std::cout << "\n";
                    assignCustomer(c);
                    break;
                }
                case 3: {
                    std::cout << "\n";
                    for (int i = 0; i < 5; i++) {
                        int items = rand() % 30 + 1;
                        Customer c(nextCustomerId++, items);
                        assignCustomer(c);
                    }
                    break;
                }
                case 4:
                    processTick();
                    break;
                case 5:
                    printDashboard();
                    break;
                case 6: {
                    MinHeap h;
                    for (int i = 0; i < NUM_COUNTERS; i++)
                        if (counters[i].isOpen)
                            h.push(&counters[i]);
                    h.printState();
                    break;
                }
                case 7: {
                    std::cout << "  Counter ID (0-5): ";
                    int id;
                    std::cin >> id;
                    if (id >= 0 && id < NUM_COUNTERS) {
                        counters[id].isOpen = !counters[id].isOpen;
                        log(counters[id].name +
                            (counters[id].isOpen ? " OPENED" : " CLOSED"));
                    }
                    break;
                }
                case 8:
                    runDemo();
                    break;
                default:
                    std::cout << "  Invalid choice.\n";
            }
        }
    }

    // --------------------------------------------------------
    //  AUTO DEMO
    // --------------------------------------------------------
    void runDemo() {
        std::cout << "\n  === AUTO DEMO — 12 customers arriving ===\n\n";

        // Batch 1: 6 customers arrive
        std::cout << "  WAVE 1 — 6 customers enter the store:\n";
        int testItems[] = {5, 22, 8, 15, 3, 30};
        for (int i = 0; i < 6; i++) {
            Customer c(nextCustomerId++, testItems[i]);
            assignCustomer(c);
        }

        printDashboard();

        // Show heap
        MinHeap h;
        for (int i = 0; i < NUM_COUNTERS; i++)
            if (counters[i].isOpen) h.push(&counters[i]);
        h.printState();

        // Service tick
        processTick();

        // Batch 2: 6 more customers
        std::cout << "\n  WAVE 2 — 6 more customers enter:\n";
        int testItems2[] = {7, 18, 2, 25, 9, 11};
        for (int i = 0; i < 6; i++) {
            Customer c(nextCustomerId++, testItems2[i]);
            assignCustomer(c);
        }

        printDashboard();
        processTick();
        printDashboard();

        std::cout << "  === DEMO COMPLETE ===\n";
    }
};

// ============================================================
//  MAIN
// ============================================================
int main() {
    SmartCheckout system;
    system.menu();
    return 0;
}
