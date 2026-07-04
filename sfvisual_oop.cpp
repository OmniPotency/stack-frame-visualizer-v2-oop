// Stack Frame Visualizer - Object-Oriented Redesign
// Original procedural version by: Haider Jalil Malik
// OOP redesign based on: "Stack Frame Visualizer: Using Object-Oriented
// Programming to Teach Low-Level Memory Concepts" (Haider Jalil Malik,
// supervised by Sir Sheikh Qaisar Ayub)
//
// Compile exactly as the original demo requires predictable stack layout:
//   g++ -O0 -fno-stack-protector -g -Wall sfvisual_oop.cpp -o sfvisual_oop
//
// -O0                  : stops the compiler from reordering/removing locals
// -fno-stack-protector : disables the stack canary so the overflow isn't
//                        caught before we get to demonstrate it
//
// A SAFE build for comparison (will detect the invalid write instead of
// letting it corrupt the return address):
//   g++ -O0 -fsanitize=address -g -Wall sfvisual_oop.cpp -o sfvisual_safe

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <cstdint>
using namespace std;

// ======================= StackSlot =======================
// Represents one 8-byte slot on the stack: a label, its address,
// and the value stored there.
class StackSlot {
private:
    string label;
    uintptr_t* address;
    uintptr_t value;
public:
    StackSlot(string lbl, uintptr_t* addr)
        : label(lbl), address(addr), value(addr ? *addr : 0) {}

    string getLabel() const { return label; }
    uintptr_t* getAddress() const { return address; }
    uintptr_t getValue() const { return value; }
    void refreshValue() { if (address) value = *address; }
};

// ======================= MemoryPrinter (abstract) =======================
// Defines HOW stack information is displayed, without committing to WHERE
// (console, file, GUI, ...). This is the abstraction layer described in
// Section 7.2 of the paper.
class MemoryPrinter {
public:
    virtual void printHeader() = 0;
    virtual void printSlot(const StackSlot& slot) = 0;
    virtual void printFooter() = 0;
    virtual ~MemoryPrinter() {}
};

class ConsoleMemoryPrinter : public MemoryPrinter {
public:
    void printHeader() override {
        cout << left << setw(20) << "Variable" << " | "
             << setw(18) << "Address" << " | " << "Value" << endl;
    }
    void printSlot(const StackSlot& slot) override {
        cout << left << setw(20) << slot.getLabel() << " | "
             << setw(18) << slot.getAddress() << " | "
             << hex << setw(16) << slot.getValue() << dec << endl;
    }
    void printFooter() override {
        cout << endl;
    }
};

// ======================= SecretDataVault =======================
// Owns the fake sensitive data. Outside code can only ever get the
// *address* of these values through controlled getters -- never the
// values directly. (Section 6.1)
class SecretDataVault {
private:
    volatile uintptr_t bypass_key; // "PFislove"
    volatile uintptr_t bank_pin;
public:
    SecretDataVault()
        : bypass_key(0x706669736C6F7665),
          bank_pin(0x4269) {}

    uintptr_t* getBypassKeyAddress() { return (uintptr_t*) &bypass_key; }
    uintptr_t* getBankPinAddress()   { return (uintptr_t*) &bank_pin; }
};

// ======================= StackFrame =======================
// Captures and organizes every slot from the vulnerable buffer up to
// (and including) the return address. Hides all the raw pointer
// arithmetic (RBP + 1, etc.) from the rest of the program. (Section 7.3)
class StackFrame {
private:
    vector<StackSlot> slots;
    uintptr_t* rbp;
    uintptr_t* returnAddress;
public:
    StackFrame() : rbp(nullptr), returnAddress(nullptr) {}

    void capture(SecretDataVault& vault, uintptr_t* arrayBase, uintptr_t* framePointer) {
        rbp = framePointer;
        returnAddress = rbp + 1;
        slots.clear();

        for (uintptr_t* p = arrayBase; p <= returnAddress; p++) {
            string label = "Stack Padding";
            if (p == vault.getBankPinAddress())        label = "Secret: Bank Pin";
            else if (p == vault.getBypassKeyAddress())  label = "Secret: Password";
            else if (p == arrayBase)                    label = "Array[0]";
            else if (p == arrayBase + 1)                label = "Array[1]";
            else if (p == rbp)                          label = "Base Pointer";
            else if (p == returnAddress)                label = "Return Address";
            slots.emplace_back(label, p);
        }
    }

    const vector<StackSlot>& getSlots() const { return slots; }
    uintptr_t* getReturnAddress() const { return returnAddress; }

    int getJumpDistance(uintptr_t* arrayBase) const {
        return static_cast<int>(returnAddress - arrayBase);
    }
};

// ======================= OverflowEngine =======================
// Handles the actual overflow: calculating nothing itself (StackFrame
// already did that), just performing the write and later verifying it.
class OverflowEngine {
public:
    void execute(uintptr_t* arrayBase, int jump, uintptr_t payload) {
        arrayBase[jump] = payload;
    }
    bool verifyCorruption(uintptr_t* returnAddress, uintptr_t payload) const {
        return *returnAddress == payload;
    }
};

// ======================= Visualizer (abstract) =======================
// Template Method pattern: run() locks in the three-phase structure,
// while each subclass defines what each phase actually does. (Section 7.1)
class Visualizer {
protected:
    MemoryPrinter* printer;
public:
    Visualizer(MemoryPrinter* p) : printer(p) {}

    virtual void runPhaseOne()   = 0;
    virtual void runPhaseTwo()   = 0;
    virtual void runPhaseThree() = 0;

    void run() {
        runPhaseOne();
        runPhaseTwo();
        runPhaseThree();
    }

    virtual ~Visualizer() {}
};

// ======================= StackOverflowVisualizer =======================
// Composed of a SecretDataVault, a StackFrame, and an OverflowEngine
// (Section 9.1) -- it owns these objects rather than inheriting from them.
class StackOverflowVisualizer : public Visualizer {
private:
    // Declaration order matters here: on a typical stack layout, members
    // declared first end up at lower addresses. Putting 'buffer' first
    // and 'vault' right after it means the secrets sit between the
    // vulnerable array and the rest of the frame -- exactly what the
    // demonstration needs to show. (In the original procedural version
    // this ordering was left to luck; here it is a documented decision.)
    volatile uintptr_t buffer[2];
    SecretDataVault vault;
    StackFrame frame;
    OverflowEngine engine;
    int jumpDistance;
    static const uintptr_t PAYLOAD = 0x0FADEDFADEDFADED;

    uintptr_t* bufferAddress() { return (uintptr_t*) &buffer[0]; }

public:
    StackOverflowVisualizer(MemoryPrinter* p)
        : Visualizer(p),
          buffer{0xAAAAAAAAAAAAAAAA, 0xBBBBBBBBBBBBBBBB},
          jumpDistance(0) {}

    // IMPORTANT STACK-LAYOUT NOTE:
    // This trick only works because this object lives as a genuine LOCAL
    // (stack) variable of some function -- see ProgramRunner::execute()
    // below -- rather than being heap-allocated with `new`. That keeps
    // 'buffer' and 'vault' physically inside that function's stack frame.
    // Because run() reaches this method through one extra call
    // (caller -> run() -> runPhaseOne()), we ask for the frame two levels
    // up so we land on the frame that actually owns this object, not
    // run()'s own throwaway frame.
    void runPhaseOne() override {
        uintptr_t* ownerFrame = (uintptr_t*) __builtin_frame_address(2);
        frame.capture(vault, bufferAddress(), ownerFrame);

        cout << "\n";
        cout << "===== 1st Phase: Memory Before Corruption =====" << endl;
        printer->printHeader();
        for (const auto& slot : frame.getSlots()) {
            printer->printSlot(slot);
        }
        printer->printFooter();
    }

    void runPhaseTwo() override {
        cout << "======== 2nd Phase: Overflow Execution ========" << endl;
        jumpDistance = frame.getJumpDistance(bufferAddress());
        cout << "The Target Jump Distance is: " << jumpDistance << " slots." << endl;
        cout << "Overwriting the return address with 0x0FADEDFADEDFADED..." << endl;
        engine.execute(bufferAddress(), jumpDistance, PAYLOAD);
        cout << "\n";
    }

    void runPhaseThree() override {
        cout << "====== 3rd Phase: Memory After Corruption ======" << endl;
        uintptr_t* retAddr = frame.getReturnAddress();
        cout << "New Return Address: 0x" << hex << *retAddr << dec << endl;
        if (engine.verifyCorruption(retAddr, PAYLOAD)) {
            cout << "(: Return Address Manipulated :)" << endl;
        }
        cout << "Program Crash Imminent..." << endl;
    }
};

// ======================= ProgramRunner =======================
// Coordinates all the objects and runs the program. (Section 5.2)
// StackOverflowVisualizer is declared as a LOCAL variable here on purpose
// -- see the note in runPhaseOne() above.
class ProgramRunner {
public:
    void execute() {
        cout << "================================================" << endl;
        cout << "          Stack Frame Visualizer (OOP)" << endl;
        cout << "             By: Haider Jalil Malik" << endl;
        cout << "================================================" << endl;

        ConsoleMemoryPrinter printer;
        StackOverflowVisualizer vis(&printer);
        vis.run();

        cout << "This is visible if crash fails" << endl;
    }
};

int main() {
    ProgramRunner runner;
    runner.execute();
    return 0;
}
