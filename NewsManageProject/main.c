#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "model.h"
#include "error.h"
#include "fileio.h"

static const char* categoryText(Category c) {
    if (c == Category_NOTICE) return "通知";
    if (c == Category_BULLETIN) return "公告";
    return "简讯";
}

static const char* statusText(NewsStatus s) {
    if (s == NewsStatus_UNDER_REVIEW) return "审核中";
    if (s == NewsStatus_PASS) return "已通过";
    return "被退回";
}

static void printDeletedNews(NewsNode* head) {
    for (NewsNode* p = head; p != NULL; p = p->next) {
        printf("deleted: %d | author=%d | %s | %s | %s | submit=%s | publish=%s | delete=%s | deleteBy=%d | comments=%d\n",
            p->id, p->authorId, p->title, categoryText(p->category), statusText(p->status),
            p->submitTime, p->publishTime, p->deleteTime, p->deleteBy, p->commentCount);
        printf("  content=[%s]\n", p->content);
    }
}

static void freeNews(NewsNode* head) {
    while (head != NULL) {
        NewsNode* next = head->next;
        free(head);
        head = next;
    }
}

static void printComments(CommentNode* head) {
    for (CommentNode* p = head; p != NULL; p = p->next) {
        printf("comment: %d | newsId=%d | userId=%d | time=%s | content=[%s]\n",
            p->id, p->newsId, p->userId, p->time, p->content);
    }
}

static void freeComments(CommentNode* head) {
    while (head != NULL) {
        CommentNode* next = head->next;
        free(head);
        head = next;
    }
}

int main(void) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    /* ---------- 已删除新闻：读取 + 修改 + 新增 + 保存 ---------- */
    NewsNode* delHead = NULL;
    int result = loadDeletedNews(&delHead);
    printf("loadDeletedNews before = %d\n", result);
    if (result != ERR_OK) {
        return 1;
    }
    printDeletedNews(delHead);

    for (NewsNode* p = delHead; p != NULL; p = p->next) {
        if (p->id == 5) {
            strcpy(p->title, "已删除的运动会通知（修改）");
        }
    }

    NewsNode* newDel = (NewsNode*)malloc(sizeof(NewsNode));
    if (newDel == NULL) {
        freeNews(delHead);
        return 1;
    }
    memset(newDel, 0, sizeof(NewsNode));
    newDel->id = 7;
    newDel->authorId = 2;
    strcpy(newDel->title, "新增删除新闻");
    strcpy(newDel->content, "这是新增的删除新闻测试。");
    newDel->category = Category_BULLETIN;
    newDel->status = NewsStatus_PASS;
    strcpy(newDel->submitTime, "2026-12-18 20:20:00");
    strcpy(newDel->publishTime, "2026-12-18 21:05:00");
    strcpy(newDel->deleteTime, "2026-12-19 11:00:00");
    newDel->deleteBy = 1;
    newDel->commentCount = 0;
    newDel->next = NULL;

    NewsNode* nTail = delHead;
    while (nTail->next != NULL) {
        nTail = nTail->next;
    }
    nTail->next = newDel;

    result = saveDeletedNews(delHead);
    printf("saveDeletedNews = %d\n", result);
    freeNews(delHead);
    delHead = NULL;

    result = loadDeletedNews(&delHead);
    printf("loadDeletedNews after = %d\n", result);
    if (result == ERR_OK) {
        printDeletedNews(delHead);
    }
    freeNews(delHead);
    delHead = NULL;

    /* ---------- 评论：读取 + 修改 + 新增 + 保存 ---------- */
    CommentNode* commentHead = NULL;
    result = loadComments(&commentHead);
    printf("loadComments before = %d\n", result);
    if (result != ERR_OK) {
        return 1;
    }
    printComments(commentHead);

    for (CommentNode* p = commentHead; p != NULL; p = p->next) {
        if (p->id == 1) {
            strcpy(p->content, "修改后的评论：写得很清楚！");
        }
    }

    CommentNode* newComment = (CommentNode*)malloc(sizeof(CommentNode));
    if (newComment == NULL) {
        freeComments(commentHead);
        return 1;
    }
    memset(newComment, 0, sizeof(CommentNode));
    newComment->id = 7;
    newComment->newsId = 5;
    newComment->userId = 2;
    strcpy(newComment->content, "新增评论保存测试。");
    strcpy(newComment->time, "2026-12-19 11:05:00");
    newComment->next = NULL;

    CommentNode* cTail = commentHead;
    while (cTail->next != NULL) {
        cTail = cTail->next;
    }
    cTail->next = newComment;

    result = saveComments(commentHead);
    printf("saveComments = %d\n", result);
    freeComments(commentHead);
    commentHead = NULL;

    result = loadComments(&commentHead);
    printf("loadComments after = %d\n", result);
    if (result == ERR_OK) {
        printComments(commentHead);
    }
    freeComments(commentHead);

    return 0;
}