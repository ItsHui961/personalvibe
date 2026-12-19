# 模拟抖音评论系统（C 语言 · 多叉树）

基于飞书文档《模拟抖音评论系统实现》完成的 C 语言作业。用**多叉树（森林）**模拟抖音评论：每条主评论是一棵树的根节点，回复作为子节点，最多嵌套 3 层。

## 数据结构

```c
typedef struct CommentNode {
    int id;                         /* 评论 ID */
    char content[MAX_CONTENT_LEN];  /* 评论内容 */
    char author[MAX_AUTHOR_LEN];    /* 作者 */
    time_t timestamp;               /* 时间戳 */
    int likeCount;                  /* 点赞数 */
    struct CommentNode* parent;     /* 父节点 */
    struct CommentNode** children;  /* 子节点数组（动态扩容） */
    int childCount, childCapacity, depth;
} CommentNode;

typedef struct {
    CommentNode** rootComments;     /* 主评论数组（森林） */
    int rootCount, rootCapacity, nextId;
} CommentSystem;
```

## 功能

- 添加主评论 / 添加回复（含 3 层深度限制与动态扩容）
- 树形显示所有评论（前序遍历，按缩进体现层级）
- 按 ID 查找、按作者查找（DFS）
- 删除评论（级联删除，后序遍历释放）
- 点赞、统计（总数 / 主评论数 / 平均回复数 / 最大深度）

## 编译与运行

```bash
# Windows（MinGW，中文输出需指定 GBK）
gcc comment_system.c -o comment_system.exe -fexec-charset=GBK
./comment_system.exe

# Linux / macOS
gcc comment_system.c -o comment_system
./comment_system
```

## 代码结构

```
comment_system.c
├── 头文件和宏定义
├── 数据结构定义（CommentNode / CommentSystem）
├── 树的基本操作（createCommentNode / addReply / initCommentSystem / addRootComment）
├── 树的遍历（displayComment / postOrderTraverse / displayAllComments）
├── 查找（findCommentById / findCommentInSystem / findCommentsByAuthor）
├── 删除（removeFromParent / deleteComment / deleteCommentFromSystem）
├── 统计和辅助（countAllComments / countTotalComments / getTreeDepth / likeComment / inputCommentInfo）
├── 菜单（showMainMenu / showSearchMenu）
└── main
```
