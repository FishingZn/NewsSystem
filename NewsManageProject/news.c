#define _CRT_SECURE_NO_WARNINGS
#include "fileio.h"
#include "model.h"
#include "error.h"
#include "util.h"
#include "news.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//发布新闻
int publishNews(UserNode* currentUser,
    NewsNode** newsHead,
    NewsNode* deletedHead,
    const char* title,
    const char* content,
    Category category) {

    char time[TIME_LEN];
    if (currentUser == NULL)return ERR_NOT_LOGGED_IN;//检验非空
    int result = isValidTitle(title);//检验标题，正文，类型
    if (result != ERR_OK)return ERR_INVALID_INPUT;
    result = isValidContent(content);
    if (result != ERR_OK)return ERR_INVALID_INPUT;
    if (category != Category_NOTICE &&
        category != Category_BULLETIN &&
        category != Category_NEWSLETTER) {
        return ERR_INVALID_INPUT;
    }

    //寻找最大id
    int maxId = 0;
    NewsNode* p = *newsHead;
    while (p != NULL) {
        if (p->id > maxId) maxId = p->id;
        p = p->next;
    }

    NewsNode* h = deletedHead;
    while (h != NULL) {
        if (h->id > maxId) maxId = h->id;
        h = h->next;
    }

    //调用获取时间
    int newId = maxId + 1;
    result = getCurrentTime(time, TIME_LEN);
    if (result != ERR_OK) {
        return ERR_TIME;
    }

    NewsNode* newNode = (NewsNode*)malloc(sizeof(NewsNode));//建立新节点
    if (newNode == NULL) {
        free(newNode);
        return ERR_MEMORY;
    }

    newNode->id = newId; //写入值
    newNode->authorId = currentUser->id;
    strcpy(newNode->title, title);
    strcpy(newNode->content, content);
    newNode->category = category;
    newNode->status = NewsStatus_UNDER_REVIEW;
    strcpy(newNode->submitTime, time);
    strcpy(newNode->publishTime,"");
    strcpy(newNode->deleteTime, "");
    newNode->deleteBy = 0;
    newNode->commentCount = 0;
    newNode->next = NULL;

    if (*newsHead == NULL) {//接入新节点
        *newsHead = newNode;
    } else {
        NewsNode* tail = *newsHead;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = newNode;
    }

    result = saveNews(*newsHead);//调用fileio写入文件
    if (result != ERR_OK) {
        if (*newsHead == newNode) {
            *newsHead = NULL;
        } else {
            NewsNode* prev = *newsHead;//建立一个临时指针
            while (prev->next != newNode) {//找到newNode前节点
                prev = prev->next;
            }
            prev->next = NULL;//把newNode从前一个节点解下来
        }

        free(newNode);//释放建立好的newNode
        return result;
    }

    return ERR_OK;
}


//decision 1 pass, 0 back
//审核
int reviewNews(NewsNode* newsHead,
    UserNode* currentUser,
    int newsId,//操作新闻id
    int decision,
    Category finalCategory) {

    char time[TIME_LEN];

    if (currentUser == NULL) return ERR_NOT_LOGGED_IN;
    if (currentUser->role != ROLE_ADMIN)return ERR_NO_PERMISSION;//检查权限
    if (finalCategory != Category_NOTICE &&
        finalCategory != Category_BULLETIN &&
        finalCategory != Category_NEWSLETTER) {//检查类型
        return ERR_INVALID_INPUT;
    }
    if (decision != 0 && decision != 1) return ERR_INVALID_INPUT;

    NewsNode* p = newsHead;//查找新闻
    while (p != NULL) {
        if (p->id == newsId) { 
            if (p->status != NewsStatus_UNDER_REVIEW) {
                return ERR_INVALID_STATE;
            }
            break; 
        }
        p = p->next;
    }
    if (p == NULL)return ERR_NOT_FOUND;

    Category saveCategory = p->category;
    NewsStatus saveStatus = p->status;
    char savePublishTime[TIME_LEN];
    strcpy(savePublishTime, p->publishTime);//保存以备回滚

    if (decision == 1) {
        if (finalCategory != Category_NOTICE &&
            finalCategory != Category_BULLETIN &&
            finalCategory != Category_NEWSLETTER) {
            return ERR_INVALID_INPUT;
        }


        //调用获取时间
        int result = getCurrentTime(time, TIME_LEN);
        if (result != ERR_OK) {
            return ERR_TIME;
        }
        p->category = finalCategory;//审核通过写入
        p->status = NewsStatus_PASS;
        strcpy(p->publishTime, time);
    } else {
        p->status = NewsStatus_RETURN;//打回写入
        p->publishTime[0] = '\0';
    }
    int result = saveNews(newsHead);
    if (result != ERR_OK) {
        p->category = saveCategory;
        p->status = saveStatus;
        strcpy(p->publishTime, savePublishTime);
        return result;
    }
    return ERR_OK;
}