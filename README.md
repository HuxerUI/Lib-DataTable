# Lib-DataTable

Lib-DataTable is a C++20 virtualized grid for [HuxerUI](https://github.com/HuxerUI/HuxerUI).
It supports horizontal and vertical scrolling, frozen headers and columns, resizable columns,
keyboard navigation and inline cell editing.

## Showcase

![A company is renamed in a table with 10,000 rows. Sorting reverses the IDs, and the first two columns stay visible while the table scrolls.](docs/showcase/subscriptions.webp)

Double-click a company to edit its name and press **Enter** to save. Sort by **ID**, then scroll
across the 100 columns to compare monthly bills while the account ID and company stay in view.

## Integration

Add a local checkout to your HuxerUI application after creating the app target.

```cmake
huxerui_use_library(my_app
    TARGET HuxerUI::DataTable
    PATH "/path/to/Lib-DataTable"
)
```

Include `<huxerui/datatable.h>` and pass a `huxerui::DataTableOptions` snapshot to
`huxerui::DataTable`. Give the table a bounded width and height. The row source maps stable IDs
to display positions, so edits can follow the same account through a sort.

The [preview](examples/preview/src/app.cpp) shows how to render custom cells, supply a text editor
and handle `SortRequested`, `SelectionRequested` and `EditSubmitted`. The application owns the row
order, selection and saved values.
