// Portable Quartermaster boundary only. The profile is a new, private working directory.
#include "../../Source/UnwrittenLands/Quartermaster/InstallationReceipt.h"
#include "../../Source/UnwrittenLands/Quartermaster/TimberPattern.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace Quartermaster;
namespace {
constexpr std::uint64_t World = 1, Beam = 101, Material = 70, Assembly = 900, Slot = 2;
constexpr ItemRef Prepared{Beam, 1001};
constexpr StackMember Neighbour{{100, 1000}};

void Check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

template<class Record>
void Save(const char* name, const Record& record) {
    Check(!std::filesystem::exists(name), "profile already used");
    std::ofstream file(name, std::ios::binary);
    file.write(reinterpret_cast<const char*>(record.data()), record.size());
    file.close();
    Check(file.good(), "incomplete write");
}

template<class Record, class T>
T Load(const char* name, bool (*decode)(std::span<const std::uint8_t>, std::uint64_t, T&)) {
    Record bytes{};
    T result{};
    std::ifstream file(name, std::ios::binary);
    file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    Check(file.good() && file.peek() == EOF && decode(bytes, World, result), name);
    return result;
}

// The prepared stock and survey are inputs. No harvest, rendering or player action is implied.
void Journey(bool fault) {
    MemberStack rack{World, 20, 1, Material, 2}, site{World, 30, 1, Material};
    rack.Members[0] = Neighbour;
    rack.Members[1] = {Prepared};
    InstalledSet frame{World, Assembly, 1};
    ItemHistory prior{World, Prepared.History, Beam, Material, 1, 3000, 4000, 9, HistoryKind::Gathered};
    prior.Facts = {KnownLength | KnownMass, 24000, 2400};
    const std::array<PatternSection, 3> pattern{{{{0,0,0}, 60}, {{1200,0,0}, 60}, {{2400,0,0}, 60}}};
    std::array<TimberSection, 3> survey{{{{0,0,0}, 75, true}, {{1200,0,0}, 75, true}, {{2400,0,0}, 75, true}}};
    const auto pick = PickMembers(rack, {&Beam, 1}, true);
    const auto moved = MoveMembers(rack, site, pick, site.Revision, true, true, true);
    Check(moved.Status == PackResult::Ready && moved.Source.Count == 1 &&
          moved.Source.Members[0] == Neighbour && moved.Destination.Count == 1 &&
          moved.Destination.Members[0].Ref == Prepared, "wrong custody");
    Check(MoveMembers(moved.Source, moved.Destination, pick, site.Revision, true, true, true).Status
          == PackResult::Stale, "duplicate handoff accepted");

    if (fault) survey[1].SoundRadiusMm = 45;
    const auto fit = AssessTimberPattern(pattern, survey, 5, 1200, 10, true);
    const auto& delivered = moved.Destination;
    const auto chosen = PickMembers(delivered, {&Beam, 1}, true);
    const InstallationOrder order{World, Assembly, frame.Revision, delivered.Revision, Slot, 1100, 2, 5000, 10};
    const InstallationAccess access{true, true, fit.Status == PatternFit::FitsSampled, true};
    const auto plan = InstallMember(delivered, frame, chosen, prior, order, access);
    if (fault) {
        Check(fit.Status == PatternFit::TooThin && fit.Section == 1 && plan.Status == PackResult::Denied &&
              plan.Stack == delivered && plan.Assembly == frame &&
              !ValidInstallationReceipt(MakeInstallationReceipt(plan, order, 77, true)), "fault leaked a member");
        std::cout << "fault fit=TooThin install=denied save=skipped read=skipped\n";
        return;
    }
    const auto receipt = MakeInstallationReceipt(plan, order, 77, true);
    Check(ValidInstallationReceipt(receipt) && plan.Stack.Count == 0 && plan.Assembly.Count == 1 &&
          plan.Assembly.Members[0].Ref.Item == Beam, "installation failed");
    Check(InstallMember(plan.Stack, plan.Assembly, chosen, prior, order, access).Status == PackResult::Stale,
          "duplicate installation accepted");
    Save("prepared.bin", EncodeItemHistory(prior));
    Save("before.bin", EncodeMemberStack(rack));
    Save("remaining.bin", EncodeMemberStack(moved.Source));
    Save("delivered.bin", EncodeMemberStack(delivered));
    Save("site.bin", EncodeMemberStack(plan.Stack));
    Save("frame.bin", EncodeInstalledSet(plan.Assembly));
    Save("receipt.bin", EncodeInstallationReceipt(receipt));
    std::cout << "write item=" << prior.Item << " rack=" << rack.Id << " site=" << delivered.Id
              << " frame=" << plan.Event.Context << " slot=" << receipt.Slot
              << " history=" << prior.History << "->" << plan.Event.History << "\n";
}

void Recover() {
    const auto before = Load<MemberStackRecord>("before.bin", DecodeMemberStack);
    const auto remaining = Load<MemberStackRecord>("remaining.bin", DecodeMemberStack);
    const auto delivered = Load<MemberStackRecord>("delivered.bin", DecodeMemberStack);
    const auto site = Load<MemberStackRecord>("site.bin", DecodeMemberStack);
    const auto frame = Load<InstalledSetRecord>("frame.bin", DecodeInstalledSet);
    const auto prior = Load<ItemHistoryRecord>("prepared.bin", DecodeItemHistory);
    const auto receipt = Load<InstallationReceiptRecord>("receipt.bin", DecodeInstallationReceipt);
    Check(before.Id == 20 && before.Revision == 1 && before.Count == 2 && before.Members[0] == Neighbour &&
          before.Members[1].Ref == Prepared && remaining.Id == before.Id && remaining.Revision == 2 &&
          remaining.Count == 1 && remaining.Members[0] == Neighbour && before.Material == Material &&
          remaining.Material == Material, "rack identity or quantity changed");
    Check(delivered.Id == 30 && delivered.Revision == 2 && delivered.Count == 1 &&
          delivered.Members[0].Ref == Prepared && delivered.Material == Material &&
          site.Id == delivered.Id && site.Count == 0 && receipt.BeforeStack == delivered.Revision,
          "delivery chain broken");
    Check(ReadInstallationReceipt(receipt, site, frame, true, true) == InstallationReadback::Exact &&
          receipt.Transaction == 77 && receipt.BeforeAssembly == 1 && receipt.Slot == Slot &&
          frame.Assembly == Assembly && frame.Count == 1 && frame.Members[0].Ref == ItemRef{Beam, 1100} &&
          frame.Members[0].Material == Material && receipt.Event.Kind == HistoryKind::Installed,
          "wrong member or stale receipt");
    const auto trace = TraceHistory(receipt.Event, {&prior, 1}, true);
    Check(trace.Status == HistoryStatus::Complete && trace.Events.size() == 2 &&
          trace.Events.front() == prior && prior.NaturalSource == 4000 && prior.Material == Material &&
          prior.Facts.LengthMm == 2400 && receipt.Event.Parents[0] == Prepared, "provenance lost");
    std::cout << "read item=" << receipt.Event.Item << " frame=" << frame.Assembly
              << " slot=" << receipt.Slot << " installed=" << frame.Count
              << " remaining=" << remaining.Count << " site=" << site.Count << "\n";
}
}

int main(int argc, char** argv) try {
    using namespace std::chrono;
    std::cout << duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count() << ' ' << BEAM_REVISION << std::endl;
    Check(argc > 1, "expected case");
    for (int i = 1; i < argc; ++i) {
        const std::string_view name(argv[i]);
        if (name == "fault") Journey(true);
        else if (name == "write") Journey(false);
        else if (name == "read" && argc == 2) Recover();
        else throw std::runtime_error("unknown case or non-isolated read");
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
