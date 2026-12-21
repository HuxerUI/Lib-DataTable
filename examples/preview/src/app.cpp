#include <array>
#include <charconv>
#include <memory>
#include <string>
#include <unordered_map>

#include <huxerui/datatable.h>
#include <huxerui/huxerui.h>

using namespace huxerui;

namespace {

constexpr std::size_t row_count = 10'000;
constexpr std::size_t column_count = 100;
using Names = std::unordered_map<std::string, std::string>;

DataTableRowSource Rows(bool descending) {
  return {
      .count = row_count,
      .id_at = [descending](std::size_t index) {
        return std::to_string(descending ? row_count - index : index + 1);
      },
      .index_of = [descending](std::string_view id) -> std::optional<std::size_t> {
        if (id.empty()) {
          return std::nullopt;
        }
        std::size_t row = 0;
        const auto [end, error] = std::from_chars(id.data(), id.data() + id.size(), row);
        if (error != std::errc{} || end != id.data() + id.size() || row == 0 || row > row_count) {
          return std::nullopt;
        }
        return descending ? row_count - row : row - 1;
      },
  };
}

std::size_t Account(const DataTableCellContext& cell) {
  return std::stoul(cell.id.row_id) - 1;
}

std::string Name(const Names& names, const DataTableCellContext& cell) {
  const auto found = names.find(cell.id.row_id);
  if (found != names.end()) return found->second;
  static constexpr std::array companies{"Northwind", "Orbit Labs", "Solace", "Fjord Studio", "Juniper", "Meridian",
                                        "Cobalt", "Kindred", "Fable", "Summit", "Oak & Pine", "Nova Works"};
  const auto id = Account(cell);
  const auto branch = id / companies.size();
  return companies[id % companies.size()] + (branch ? " " + std::to_string(branch + 1) : std::string{});
}

std::vector<DataTableColumn> Columns(std::shared_ptr<const Names> names) {
  std::vector<DataTableColumn> columns;
  columns.reserve(column_count);
  columns.push_back({
      .id = "id",
      .header = "ID",
      .width = {.initial = 76.0F, .min = 56.0F, .max = 160.0F},
      .sortable = true,
      .render_cell = [](const DataTableCellContext& cell) -> DataTableCellContent {
        return {Text(cell.id.row_id), cell.id.row_id};
      },
  });
  columns.push_back({
      .id = "name",
      .header = "Company",
      .width = {.initial = 206.0F, .min = 88.0F, .max = 280.0F},
      .render_cell = [names](const DataTableCellContext& cell) -> DataTableCellContent {
        const std::string label = Name(*names, cell);
        static const std::array colors{Color::Rgb(52, 96, 209), Color::Rgb(124, 77, 194), Color::Rgb(19, 137, 119),
                                       Color::Rgb(221, 109, 56), Color::Rgb(43, 138, 188), Color::Rgb(194, 74, 119)};
        const auto id = Account(cell);
        const bool has_initial = !label.empty() && label.front() >= 'A' && label.front() <= 'Z';
        const auto mark = Stack{Text(has_initial ? label.substr(0, 1) : "#")
                                    .Style({Font::System(13).WithWeight(FontWeight::Bold), Color::White()})}
                              .With(Frame{.width = 26, .height = 26}, CornerRadius(7), Background(colors[id % colors.size()]),
                                    Align{HorizontalAlignment::Center, VerticalAlignment::Center});
        return {Row{mark, Text(label).Style({Font::System(14).WithWeight(FontWeight::SemiBold)})}
                    .With(Spacing(9), CrossAlign(CrossAxisAlignment::Center)), label};
      },
      .editor = DataTableEditor{
          .initial_text = [names](const DataTableCellContext& cell) { return Name(*names, cell); },
          .render = [](const DataTableEditContext& edit) {
            return TextField(edit.draft)
                .Variant(TextFieldVariant::Standard)
                .VerticalAlign(TextVerticalAlign::Center)
                .InputConfiguration({.action = TextInputAction::Done})
                .OnChanged([draft = edit.draft](const TextEditingValue& next) { draft = next; })
                .OnSubmitted(edit.commit)
                .With(
                    Padding(EdgeInsets{.top = 4.0F, .right = 8.0F, .bottom = 4.0F, .left = 8.0F}),
                    Semantics{.label = "Company"},
                    edit.focus_target
                );
          },
      },
  });

  columns.push_back({
      .id = "status",
      .header = "Status",
      .width = {.initial = 124.0F},
      .render_cell = [](const DataTableCellContext& cell) -> DataTableCellContent {
        const auto id = Account(cell);
        const auto status = id % 7 == 3 ? 2 : id % 4 == 1 ? 1 : 0;
        static constexpr std::array labels{"Active", "Trial", "Past due"};
        static const std::array ink{Color::Rgb(8, 113, 83), Color::Rgb(51, 86, 190), Color::Rgb(166, 69, 19)};
        static const std::array fill{Color::Rgb(215, 247, 231), Color::Rgb(227, 236, 255), Color::Rgb(255, 235, 214)};
        return {Row{Text(labels[status]).Style({Font::System(13).WithWeight(FontWeight::SemiBold), ink[status]})
                    .With(Padding(EdgeInsets::Symmetric(10, 4)), Background(fill[status]), CornerRadius(12))}, labels[status]};
      },
  });
  for (std::size_t index = 3; index < column_count; ++index) {
    static constexpr std::array fields{"Plan", "Seats", "Monthly bill", "Region"};
    static constexpr std::array months{"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const auto month = index < 7 ? 0 : index - 7;
    const auto header = index < 7 ? std::string(fields[index - 3]) :
        std::string(months[11 - month % 12]) + " " + std::to_string(2026 - month / 12);
    columns.push_back({
        .id = header,
        .header = header,
        .width = {.initial = index == 4 ? 84.0F : 126.0F},
        .render_cell = [index](const DataTableCellContext& cell) -> DataTableCellContent {
          static constexpr std::array plans{"Business", "Starter", "Pro"};
          static constexpr std::array regions{"Americas", "Asia Pacific", "Europe", "Africa"};
          static constexpr std::array rates{32, 8, 18};
          const auto id = Account(cell);
          const auto seats = 3 + (id * 37 + 61) % 89;
          std::string label;
          switch (index) {
          case 3: label = plans[id % 3]; break;
          case 4: label = std::to_string(seats); break;
          case 6: label = regions[id % 4]; break;
          default:
            const auto count = index == 5 ? seats : 3 + (id * 37 + index * 13) % 89;
            label = "$" + std::to_string(count * rates[id % 3]) + ".00";
          }
          return {Text(label), label};
        },
    });
  }
  return columns;
}

[[huxerui::composable]] View Preview() {
  const auto sort = UseState(DataTableSort{"id", DataTableSortDirection::Ascending});
  const auto selected = UseState(std::optional<DataTableCellId>{});
  const auto names = UseState(Names{});
  const DataTableSort& sort_value = sort;
  const Names& name_values = names;

  return Column {
    Row {
      Text("Subscriptions").Style({Font::System(23).WithWeight(FontWeight::SemiBold)}).With(Grow(1.0F)),
      Text("10,000 accounts   /   100 columns", TextRole::Label).With(Foreground(UseTheme().colors.primary)),
    }.With(CrossAlign(CrossAxisAlignment::Center)),
    Text("Double-click a company or press F2 to rename it. Enter saves your changes. Esc cancels."),
    DataTable({
        .rows = Rows(sort_value.direction == DataTableSortDirection::Descending),
        .columns = Columns(std::make_shared<const Names>(name_values)),
        .row_height = 46.0F,
        .frozen_column_count = 2,
        .sort = sort_value,
        .selected_cell = selected,
    })
        .On<DataTableEvents::SortRequested>([sort](const DataTableSort& next) { sort = next; })
        .On<DataTableEvents::SelectionRequested>([selected](const DataTableCellId& cell) { selected = cell; })
        .On<DataTableEvents::EditSubmitted>([names](const DataTableEditRequest& edit) {
          names.Update([&edit](Names& current) { current.insert_or_assign(edit.cell_id.row_id, edit.text); });
        })
        .With(Grow(1.0F), Border{.color = UseTheme().colors.surface_container_highest}),
  }.With(Padding(20.0F), Spacing(12.0F), CrossAlign(CrossAxisAlignment::Stretch), Background(UseTheme().colors.background));
}

View App() {
  return Preview();
}

} // namespace

const Application application{
    App,
    {
        .window = {
            .title = "DataTable Preview",
            .initial_size = {910.0F, 564.0F},
        },
    }
};
