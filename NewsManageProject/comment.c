#define _CRT_SECURE_NO_WARNINGS
#include "fileio.h"
#include "model.h"
#include "error.h"
#include "util.h"
#include "comment.h"
#include "news.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int addComment(CommentNode** commentHead,
    NewsNode* newsHead,
    UserNode* currentUser,
    int newsId,
    const char* content) {

    if (currentUser == NULL)return ERR_NOT_LOGGED_IN;
    if(content == NULL || content[0] == '\0' ||
        strlen(content) >= COMMENT_LEN) {
        return ERR_INVALID_INPUT;
    }

    NewsNode* target = findNewsById(newsHead, newsId);//如果新闻没通过，不许评论
    if (target == NULL) return ERR_NOT_FOUND;
    if (target->status != NewsStatus_PASS) return ERR_INVALID_STATE;

    char time[TIME_LEN];
    int result = getCurrentTime(time, TIME_LEN);//获取评论时间
    if (result != ERR_OK) return result;

    CommentNode* newNode = malloc(sizeof(CommentNode));//建立新节点
    if (newNode == NULL) {
        return ERR_MEMORY;
    }
    newNode->next = NULL;

    CommentNode** pp = commentHead;//找尾巴
    while (*pp != NULL ) {
        pp = &((*pp)->next);
    }

    int maxId = 0;//找最大id
    for (CommentNode* c = *commentHead; c != NULL; c = c->next) {
        if (c->id > maxId) maxId = c->id;
    }

    newNode->id = maxId + 1;//填信息
    newNode->newsId = newsId;
    newNode->userId = currentUser->id;
    strcpy(newNode->content, content);
    strcpy(newNode->time, time);

    *pp = newNode;//尾插

    result = saveComments(*commentHead);//保存
    if (result != ERR_OK) {
        *pp = NULL;
        free(newNode);
        return result;
    }

    //增加评论数
    result = newsChangeCommentCount(newsHead, newsId, 1);//调用news.c中增加评论函数
    if (result != ERR_OK) {
        *pp = NULL;
        free(newNode);
        saveComments(*commentHead);
        return result;
    }

    return ERR_OK;
}