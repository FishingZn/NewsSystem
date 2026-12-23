#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "model.h"
#include "error.h"
#include "fileio.h"
#include "ui.h"

static void freeUserNodes(UserNode* p);
static void freeNewsNodes(NewsNode* p);
static void freeCommentNodes(CommentNode* p);

int main(void) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    UserNode* userHead = NULL;
    NewsNode* newsHead = NULL;
    NewsNode* deletedHead = NULL;
    CommentNode* commentHead = NULL;

    int result;
    int exitCode = 0;

    //读入数据
    result = loadUsers(&userHead);//用户列表
    if (result != ERR_OK) {
        printf("加载用户数据失败，错误码：%d\n", result);
        exitCode = 1;
        goto cleanup;
    }

    result = loadNews(&newsHead);//新闻列表
    if (result != ERR_OK) {
        printf("加载新闻数据失败，错误码：%d\n", result);
        exitCode = 1;
        goto cleanup;
    }

    result = loadDeletedNews(&deletedHead);//删除新闻列表
    if (result != ERR_OK) {
        printf("加载已删除新闻数据失败，错误码：%d\n", result);
        exitCode = 1;
        goto cleanup;
    }

    result = loadComments(&commentHead);//评论列表
    if (result != ERR_OK) {
        printf("加载评论数据失败，错误码：%d\n", result);
        exitCode = 1;
        goto cleanup;
    }



    result = uiRun(&userHead, &newsHead, &deletedHead, &commentHead);//启动菜单
    if (result != ERR_OK) {
        printf("界面异常退出，错误码：%d\n", result);
        exitCode = 1;
    }



    //保存数据
    result = saveUsers(userHead);
    if (result != ERR_OK) {
        printf("保存用户数据失败，错误码：%d\n", result);
        exitCode = 1;
    }

    result = saveNews(newsHead);
    if (result != ERR_OK) {
        printf("保存新闻数据失败，错误码：%d\n", result);
        exitCode = 1;
    }

    result = saveDeletedNews(deletedHead);
    if (result != ERR_OK) {
        printf("保存已删除新闻数据失败，错误码：%d\n", result);
        exitCode = 1;
    }

    result = saveComments(commentHead);
    if (result != ERR_OK) {
        printf("保存评论数据失败，错误码：%d\n", result);
        exitCode = 1;
    }

cleanup:
    freeUserNodes(userHead);
    freeNewsNodes(newsHead);
    freeNewsNodes(deletedHead);
    freeCommentNodes(commentHead);

    return exitCode;
}



static void freeUserNodes(UserNode* p) {
    while (p != NULL) {
        UserNode* next = p->next;
        free(p);
        p = next;
    }
}

static void freeNewsNodes(NewsNode* p) {
    while (p != NULL) {
        NewsNode* next = p->next;
        free(p);
        p = next;
    }
}

static void freeCommentNodes(CommentNode* p) {
    while (p != NULL) {
        CommentNode* next = p->next;
        free(p);
        p = next;
    }
}
