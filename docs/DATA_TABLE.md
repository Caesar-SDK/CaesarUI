# DataTable · 数据展示

组件在 [data_table.hpp](../ui/include/caesarui/data_table.hpp)。表头、选择、滚动与编辑在库中处理。业务记录、筛选表达式和显示顺序归宿主所有。完整实现可对照 [Records 与 grid](../examples/gallery/data_pages.hpp)。

![表格浅色](preview/table-light.png)

## 最小示例

下例使用数组下标作为稳定键，前提是记录不被删除或移动。真实项目可使用数据库中的非负整数键，再通过映射查找记录。打开 `ImGuiConfigFlags_NavEnableKeyboard` 后可用方向键、F2 和回车。

```cpp
#include <caesarui/caesarui.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>

struct Collections {
    struct Row { char name[96]; int count; };
    Row rows[3] = {{"Atlas", 391}, {"Cobalt", 464}, {"Halo", 125}};
    std::array<int, 3> order = {0, 1, 2};
    caesarui::TableState state;

    // 从已打开的 ImGui 窗口内调用。
    void draw() {
        const caesarui::DataColumn columns[] = {
            {"Collection", 3}, {"Items", 1, true}
        };
        const auto result = caesarui::DataTable(
            "collections", columns, 2, int(order.size()), state,
            [&](int visibleIndex) { return order[visibleIndex]; },
            [&](const caesarui::TableCell& cell) {
                auto& item = rows[cell.key];
                if (cell.column == 0) {
                    cell.EditableText(item.name, sizeof item.name);
                } else {
                    char text[32];
                    std::snprintf(text, sizeof text, "%d", item.count);
                    cell.Text(text);
                }
            },
            {.height = ImGui::GetFrameHeight() * 7,
             .minWidth = ImGui::GetFontSize() * 20, .editColumn = 0});

        if (result.sortChanged || result.edited >= 0) {
            std::sort(order.begin(), order.end(), [&](int a, int b) {
                if (state.descending) std::swap(a, b);
                if (state.sortColumn == 0) {
                    int cmp = std::strcmp(rows[a].name, rows[b].name);
                    if (cmp != 0) return cmp < 0;
                } else if (rows[a].count != rows[b].count) {
                    return rows[a].count < rows[b].count;
                }
                return a < b;
            });
        }
    }
};
```

## 交互和状态

- 每个表格实例保留一份 `TableState`，每行提供唯一、稳定的非负整数键。表格 ID 在同一窗口内应唯一。键值 `-1` 表示没有选择或事件。
- `DataColumn` 按标题、相对列宽、是否右对齐、是否可排序声明。列数范围 1 到 64。`TableOptions` 中的尺寸以屏幕像素表示。列宽不足时通过 `minWidth` 启用横向滚动。表头冻结，保留调整列宽和拖动换序的能力。
- 默认使用固定行高。标准 100% 下表头约 38、行高约 50、单侧留白 14。选中行保留强调色标记，状态同时带文字。可使用 `cell.Status("Ready", caesarui::Severity::Success)`。单元格回调按可见范围触发，不要依赖它遍历全部记录。自绘内容应限制在 `origin`、`width` 和 `height` 给出的区域。
- `TableResult::activated` 返回双击、F2 或回车激活的键。指定 `editColumn` 并调用 `EditableText` 后会出现单行编辑器。缓冲区必须是有终止符的可写 UTF-8 字符数组，容量包括末尾零。回车或失焦提交非空修改，`edited` 返回修改的键。Esc、空名称或编辑器滚出可见范围会取消草稿。长文本显示省略号，悬停可看完整值。
- `sortChanged` 表示本帧接收到新排序条件，初次显示也可能触发。对 `state.sortColumn` 使用声明时的列编号。完成当帧绘制后再更新顺序数组。清空或变更筛选时由宿主处理已隐藏的选择，并将 `resetScroll` 置真一帧。示例使用 UTF-8 字节序，语言相关排序可换成宿主的本地化比较器。
- 当前为单选、单列排序和单文本列编辑。持久化、数据校验、并发冲突和撤销需要由业务层提供。交互回归见 [data_table_test.cpp](../tests/data_table_test.cpp)。
