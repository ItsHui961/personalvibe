/*
 * 模拟抖音评论系统实现
 * 数据结构：多叉树（森林）—— 每条主评论是一棵树的根，回复是子节点
 * 编译：gcc comment_system.c -o comment_system.exe -fexec-charset=GBK
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_CONTENT_LEN 512      /* 评论内容最大长度 */
#define MAX_AUTHOR_LEN 64        /* 作者名称最大长度 */
#define MAX_DEPTH 3              /* 最大嵌套深度（抖音限制 3 层） */
#define INIT_CHILDREN_CAPACITY 4 /* 子节点数组初始容量 */

/* ---------- 数据结构定义 ---------- */

/* 评论节点（多叉树节点） */
typedef struct CommentNode {
    int id;                         /* 评论 ID，唯一标识 */
    char content[MAX_CONTENT_LEN];  /* 评论内容 */
    char author[MAX_AUTHOR_LEN];    /* 作者名称 */
    time_t timestamp;               /* 时间戳 */
    int likeCount;                  /* 点赞数 */

    struct CommentNode* parent;     /* 父节点指针，NULL 表示主评论 */
    struct CommentNode** children;  /* 子节点数组（动态分配） */

    int childCount;                 /* 当前子节点数量 */
    int childCapacity;              /* 子节点数组容量 */
    int depth;                      /* 嵌套深度，0 表示主评论 */
} CommentNode;

/* 评论系统（管理所有评论，本质是森林） */
typedef struct {
    CommentNode** rootComments;     /* 主评论数组 */
    int rootCount;                  /* 主评论数量 */
    int rootCapacity;               /* 主评论数组容量 */
    int nextId;                     /* 下一个可用的评论 ID */
} CommentSystem;

/* ---------- 函数声明 ---------- */
CommentNode* createCommentNode(int id, char* content, char* author);
int addReply(CommentNode* parent, CommentNode* reply);
void initCommentSystem(CommentSystem* system);
int addRootComment(CommentSystem* system, CommentNode* comment);
void displayComment(CommentNode* node, int indent);
void postOrderTraverse(CommentNode* node, void (*visit)(CommentNode*));
void displayAllComments(CommentSystem* system);
CommentNode* findCommentById(CommentNode* root, int id);
CommentNode* findCommentInSystem(CommentSystem* system, int id);
void findCommentsByAuthor(CommentNode* root, char* author,
                          CommentNode** results, int* count, int maxResults);
void removeFromParent(CommentNode* parent, CommentNode* child);
void deleteComment(CommentNode* node);
int deleteCommentFromSystem(CommentSystem* system, int id);
int countAllComments(CommentNode* root);
int countTotalComments(CommentSystem* system);
int getTreeDepth(CommentNode* root);
int getSystemMaxDepth(CommentSystem* system);
void likeComment(CommentNode* comment);
void inputCommentInfo(char* content, char* author);
void showMainMenu(void);
void showSearchMenu(void);
void freeSingleNode(CommentNode* node);

/* ---------- 第三阶段：树的基本操作 ---------- */

/* 创建新的评论节点 */
CommentNode* createCommentNode(int id, char* content, char* author) {
    CommentNode* node = (CommentNode*)malloc(sizeof(CommentNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    node->id = id;
    strcpy(node->content, content);
    strcpy(node->author, author);
    node->timestamp = time(NULL);
    node->likeCount = 0;

    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;
    node->depth = 0;

    return node;
}

/* 添加回复（建立父子关系） */
int addReply(CommentNode* parent, CommentNode* reply) {
    int newCapacity;
    CommentNode** newChildren;

    if (parent == NULL || reply == NULL) {
        return 0;
    }

    /* 检查深度限制 */
    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度（%d层）！无法添加回复。\n", MAX_DEPTH);
        return 0;
    }

    /* 检查是否需要扩展子节点数组（文档此处留空，补全 realloc 逻辑） */
    if (parent->childCount >= parent->childCapacity) {
        newCapacity = (parent->childCapacity == 0)
                          ? INIT_CHILDREN_CAPACITY
                          : parent->childCapacity * 2;
        newChildren = (CommentNode**)realloc(
            parent->children, newCapacity * sizeof(CommentNode*));
        if (newChildren == NULL) {
            printf("内存分配失败，无法添加回复！\n");
            return 0;
        }
        parent->children = newChildren;
        parent->childCapacity = newCapacity;
    }

    /* 建立父子关系 */
    parent->children[parent->childCount] = reply;
    reply->parent = parent;
    reply->depth = parent->depth + 1;
    parent->childCount++;

    printf("回复添加成功！\n");
    return 1;
}

/* 初始化评论系统 */
void initCommentSystem(CommentSystem* system) {
    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
    system->nextId = 1;
}

/* 添加主评论 */
int addRootComment(CommentSystem* system, CommentNode* comment) {
    int newCapacity;
    CommentNode** newRoots;

    if (system == NULL || comment == NULL) {
        return 0;
    }

    /* 检查是否需要扩展主评论数组（文档此处留空，补全 realloc 逻辑） */
    if (system->rootCount >= system->rootCapacity) {
        newCapacity = (system->rootCapacity == 0)
                          ? INIT_CHILDREN_CAPACITY
                          : system->rootCapacity * 2;
        newRoots = (CommentNode**)realloc(
            system->rootComments, newCapacity * sizeof(CommentNode*));
        if (newRoots == NULL) {
            printf("内存分配失败，无法添加主评论！\n");
            return 0;
        }
        system->rootComments = newRoots;
        system->rootCapacity = newCapacity;
    }

    /* 确保是主评论 */
    comment->parent = NULL;
    comment->depth = 0;

    system->rootComments[system->rootCount] = comment;
    system->rootCount++;

    printf("主评论添加成功！\n");
    return 1;
}

/* ---------- 第四阶段：树的遍历 ---------- */

/* 前序遍历：先显示当前评论，再递归显示子评论 */
void displayComment(CommentNode* node, int indent) {
    int i;
    if (node == NULL) return;

    for (i = 0; i < indent; i++) {
        printf("  ");
    }

    printf("[%s] %s (点赞: %d, ID: %d)\n",
           node->author, node->content, node->likeCount, node->id);

    for (i = 0; i < node->childCount; i++) {
        displayComment(node->children[i], indent + 1);
    }
}

/* 后序遍历：先处理子节点，再处理当前节点 */
void postOrderTraverse(CommentNode* node, void (*visit)(CommentNode*)) {
    int i;
    if (node == NULL) return;

    for (i = 0; i < node->childCount; i++) {
        postOrderTraverse(node->children[i], visit);
    }
    visit(node);
}

/* 显示所有主评论及其回复 */
void displayAllComments(CommentSystem* system) {
    int i;
    if (system->rootCount == 0) {
        printf("暂无评论！\n");
        return;
    }

    printf("\n========== 评论列表 ==========\n");
    for (i = 0; i < system->rootCount; i++) {
        printf("\n--- 主评论 %d ---\n", i + 1);
        displayComment(system->rootComments[i], 0);
    }
    printf("\n==============================\n\n");
}

/* 释放单个节点（供后序遍历调用） */
void freeSingleNode(CommentNode* node) {
    if (node == NULL) return;
    if (node->children != NULL) {
        free(node->children);
        node->children = NULL;
    }
    free(node);
}

/* ---------- 第五阶段：查找操作 ---------- */

/* 深度优先搜索：在子树中根据 ID 查找评论 */
CommentNode* findCommentById(CommentNode* root, int id) {
    int i;
    if (root == NULL) return NULL;

    if (root->id == id) {
        return root;
    }

    for (i = 0; i < root->childCount; i++) {
        CommentNode* found = findCommentById(root->children[i], id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

/* 在整个系统中查找评论 */
CommentNode* findCommentInSystem(CommentSystem* system, int id) {
    int i;
    for (i = 0; i < system->rootCount; i++) {
        CommentNode* found = findCommentById(system->rootComments[i], id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

/* 查找某个作者的所有评论 */
void findCommentsByAuthor(CommentNode* root, char* author,
                          CommentNode** results, int* count, int maxResults) {
    int i;
    if (root == NULL || *count >= maxResults) return;

    if (strcmp(root->author, author) == 0) {
        results[*count] = root;
        (*count)++;
    }

    for (i = 0; i < root->childCount; i++) {
        findCommentsByAuthor(root->children[i], author, results, count, maxResults);
    }
}

/* ---------- 第六阶段：删除操作 ---------- */

/* 从父节点的子节点数组中移除指定节点 */
void removeFromParent(CommentNode* parent, CommentNode* child) {
    int index = -1;
    int i;
    if (parent == NULL || child == NULL) return;

    for (i = 0; i < parent->childCount; i++) {
        if (parent->children[i] == child) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("未找到子节点！\n");
        return;
    }

    for (i = index; i < parent->childCount - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }
    parent->childCount--;
}

/* 删除评论及其所有子评论（级联删除，后序遍历） */
void deleteComment(CommentNode* node) {
    int i;
    if (node == NULL) return;

    /* 从后往前删除子节点，避免索引错乱 */
    for (i = node->childCount - 1; i >= 0; i--) {
        deleteComment(node->children[i]);
    }

    if (node->parent != NULL) {
        removeFromParent(node->parent, node);
    }

    if (node->children != NULL) {
        free(node->children);
        node->children = NULL;
    }

    free(node);
}

/* 从系统中删除指定 ID 的评论 */
int deleteCommentFromSystem(CommentSystem* system, int id) {
    CommentNode* target = findCommentInSystem(system, id);
    int i, j;

    if (target == NULL) {
        printf("未找到ID为 %d 的评论！\n", id);
        return 0;
    }

    /* 主评论：先从主评论数组中移除 */
    if (target->parent == NULL) {
        for (i = 0; i < system->rootCount; i++) {
            if (system->rootComments[i] == target) {
                for (j = i; j < system->rootCount - 1; j++) {
                    system->rootComments[j] = system->rootComments[j + 1];
                }
                system->rootCount--;
                break;
            }
        }
    }

    deleteComment(target);
    printf("评论 %d 及其所有回复已删除！\n", id);
    return 1;
}

/* ---------- 第七阶段：统计和辅助功能 ---------- */

/* 统计某个评论及其所有子评论的总数 */
int countAllComments(CommentNode* root) {
    int count = 1;
    int i;
    if (root == NULL) return 0;

    for (i = 0; i < root->childCount; i++) {
        count += countAllComments(root->children[i]);
    }
    return count;
}

/* 统计系统中的总评论数 */
int countTotalComments(CommentSystem* system) {
    int total = 0;
    int i;
    for (i = 0; i < system->rootCount; i++) {
        total += countAllComments(system->rootComments[i]);
    }
    return total;
}

/* 计算树的最大深度 */
int getTreeDepth(CommentNode* root) {
    int maxChildDepth = 0;
    int i, childDepth;
    if (root == NULL) return 0;
    if (root->childCount == 0) return 1;

    for (i = 0; i < root->childCount; i++) {
        childDepth = getTreeDepth(root->children[i]);
        if (childDepth > maxChildDepth) {
            maxChildDepth = childDepth;
        }
    }
    return 1 + maxChildDepth;
}

/* 计算整个系统的最大树深度 */
int getSystemMaxDepth(CommentSystem* system) {
    int maxDepth = 0;
    int i, d;
    for (i = 0; i < system->rootCount; i++) {
        d = getTreeDepth(system->rootComments[i]);
        if (d > maxDepth) maxDepth = d;
    }
    return maxDepth;
}

/* 给评论点赞 */
void likeComment(CommentNode* comment) {
    if (comment == NULL) {
        printf("评论不存在！\n");
        return;
    }
    comment->likeCount++;
    printf("评论 %d 点赞成功！当前点赞数：%d\n", comment->id, comment->likeCount);
}

/* 输入评论信息 */
void inputCommentInfo(char* content, char* author) {
    printf("请输入评论内容：");
    fgets(content, MAX_CONTENT_LEN, stdin);
    content[strcspn(content, "\n")] = 0;

    printf("请输入作者名称：");
    fgets(author, MAX_AUTHOR_LEN, stdin);
    author[strcspn(author, "\n")] = 0;
}

/* ---------- 第八阶段：菜单系统 ---------- */

/* 主菜单 */
void showMainMenu(void) {
    printf("\n========== 评论系统 ==========\n");
    printf("1. 添加主评论\n");
    printf("2. 添加回复\n");
    printf("3. 显示所有评论\n");
    printf("4. 查找评论\n");
    printf("5. 删除评论\n");
    printf("6. 点赞评论\n");
    printf("7. 统计信息\n");
    printf("0. 退出程序\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* 查找子菜单 */
void showSearchMenu(void) {
    printf("\n========== 查找评论 ==========\n");
    printf("1. 根据ID查找\n");
    printf("2. 根据作者查找\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ---------- 第九阶段：主程序整合 ---------- */

int main(void) {
    CommentSystem system;
    int choice, subChoice;
    int commentId, parentId;
    int i;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];

    initCommentSystem(&system);

    printf("欢迎使用评论系统！\n");

    while (1) {
        showMainMenu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n') { /* 清空非法输入 */ }
            printf("输入无效，请重新输入！\n");
            continue;
        }
        getchar(); /* 清除输入缓冲区中的换行符 */

        switch (choice) {
            case 1: /* 添加主评论 */
                inputCommentInfo(content, author);
                {
                    CommentNode* newComment = createCommentNode(
                        system.nextId++, content, author);
                    if (newComment != NULL) {
                        addRootComment(&system, newComment);
                    }
                }
                break;

            case 2: /* 添加回复 */
                printf("请输入要回复的评论ID：");
                if (scanf("%d", &parentId) != 1) {
                    while (getchar() != '\n') { }
                    break;
                }
                getchar();
                {
                    CommentNode* parent = findCommentInSystem(&system, parentId);
                    if (parent != NULL) {
                        inputCommentInfo(content, author);
                        {
                            CommentNode* newReply = createCommentNode(
                                system.nextId, content, author);
                            if (newReply != NULL) {
                                if (addReply(parent, newReply)) {
                                    system.nextId++;
                                } else {
                                    free(newReply);
                                }
                            }
                        }
                    } else {
                        printf("未找到ID为 %d 的评论！\n", parentId);
                    }
                }
                break;

            case 3: /* 显示所有评论 */
                displayAllComments(&system);
                break;

            case 4: /* 查找评论（子菜单） */
                while (1) {
                    showSearchMenu();
                    if (scanf("%d", &subChoice) != 1) {
                        while (getchar() != '\n') { }
                        printf("输入无效，请重新输入！\n");
                        continue;
                    }
                    getchar();

                    switch (subChoice) {
                        case 1: /* 根据 ID 查找 */
                            printf("请输入要查找的评论ID：");
                            if (scanf("%d", &commentId) != 1) {
                                while (getchar() != '\n') { }
                                break;
                            }
                            getchar();
                            {
                                CommentNode* found = findCommentInSystem(&system, commentId);
                                if (found != NULL) {
                                    printf("\n查找结果：\n");
                                    displayComment(found, 0);
                                    printf("\n");
                                } else {
                                    printf("未找到ID为 %d 的评论！\n", commentId);
                                }
                            }
                            break;

                        case 2: /* 根据作者查找 */
                            printf("请输入作者名称：");
                            fgets(author, MAX_AUTHOR_LEN, stdin);
                            author[strcspn(author, "\n")] = 0;

                            printf("\n%s 的所有评论：\n", author);
                            for (i = 0; i < system.rootCount; i++) {
                                CommentNode* results[100];
                                int count = 0;
                                int j;
                                findCommentsByAuthor(system.rootComments[i],
                                                     author, results, &count, 100);
                                for (j = 0; j < count; j++) {
                                    displayComment(results[j], 0);
                                    printf("\n");
                                }
                            }
                            break;

                        case 0:
                            goto main_menu;

                        default:
                            printf("无效选择，请重新输入！\n");
                            break;
                    }
                }
            main_menu:
                break;

            case 5: /* 删除评论 */
                printf("请输入要删除的评论ID：");
                if (scanf("%d", &commentId) != 1) {
                    while (getchar() != '\n') { }
                    break;
                }
                getchar();
                deleteCommentFromSystem(&system, commentId);
                break;

            case 6: /* 点赞评论 */
                printf("请输入要点赞的评论ID：");
                if (scanf("%d", &commentId) != 1) {
                    while (getchar() != '\n') { }
                    break;
                }
                getchar();
                {
                    CommentNode* target = findCommentInSystem(&system, commentId);
                    if (target != NULL) {
                        likeComment(target);
                    } else {
                        printf("未找到ID为 %d 的评论！\n", commentId);
                    }
                }
                break;

            case 7: /* 统计信息 */
                printf("\n========== 统计信息 ==========\n");
                printf("主评论数量：%d\n", system.rootCount);
                printf("总评论数量：%d\n", countTotalComments(&system));
                printf("树的最大深度：%d\n", getSystemMaxDepth(&system));
                if (system.rootCount > 0) {
                    printf("平均每主评论回复数：%.2f\n",
                           (float)(countTotalComments(&system) - system.rootCount)
                               / system.rootCount);
                }
                printf("==============================\n\n");
                break;

            case 0: /* 退出程序：释放全部内存 */
                for (i = 0; i < system.rootCount; i++) {
                    postOrderTraverse(system.rootComments[i], freeSingleNode);
                }
                if (system.rootComments != NULL) {
                    free(system.rootComments);
                }
                printf("感谢使用，再见！\n");
                return 0;

            default:
                printf("无效选择，请重新输入！\n");
                break;
        }
    }

    return 0;
}
