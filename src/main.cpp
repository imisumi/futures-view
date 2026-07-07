#include <cstdint>
#include <iostream>

#include <date/date.h> // year_month_day, floor<days>

#include <databento/dbn_file_store.hpp>
#include <databento/enums.hpp>      // KeepGoing
#include <databento/pretty.hpp>     // pretty::Px
#include <databento/record.hpp>     // MboMsg
#include <databento/symbol_map.hpp> // PitSymbolMap

int main(int argc, char **argv) {
  using namespace databento;

//   const std::string path = "C:\\Users\\ichiro\\Documents\\dev\\trading-view\\data\\GLBX.MDP3\\mbo\\glbx-mdp3-20260630.mbo.dbn";
  const std::string path = "C:\\Users\\ichiro\\Documents\\dev\\trading-view\\data\\GLBX.MDP3\\mbo\\glbx-mdp3-20260630.mbo.dbn.zst";

  // How many records to print in full; the rest are only counted.
  constexpr int kPrintLimit = 1;

  DbnFileStore store{path};

  PitSymbolMap symbols;
  std::uint64_t count = 0;

  store.Replay(
      [&symbols](Metadata &&metadata) {
        // Build the instrument_id -> symbol map for this session's date,
        // derived from the file's own time range.
        const date::year_month_day day{date::floor<date::days>(metadata.start)};
        symbols = PitSymbolMap{metadata, day};

        std::cout << "dataset=" << metadata.dataset
                  << " schema=" << ToString(metadata.schema.value_or(Schema{}))
                  << " start=" << metadata.start.time_since_epoch().count()
                  << " end=" << metadata.end.time_since_epoch().count()
                  << " symbol_map_size=" << symbols.Size() << '\n';
      },
      [&](const Record &record) {
        const auto &mbo = record.Get<MboMsg>();

        if (count < kPrintLimit) {
          // Look up the symbol, falling back to the raw id if unmapped.
          const auto it = symbols.Find(mbo.hd.instrument_id);
          const std::string symbol =
              it != symbols.Map().end()
                  ? it->second
                  : "<id " + std::to_string(mbo.hd.instrument_id) + ">";
          std::cout << "symbol=" << symbol << '\n' << mbo << "\n\n";
        }

        ++count;
        return KeepGoing::Continue; // read the whole file to get the total
      });

  std::cout << "total MBO messages: " << count << '\n';

  return 0;
}
