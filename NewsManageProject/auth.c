#define _CRT_SECURE_NO_WARNINGS
#include "fileio.h"
#include "model.h"
#include "error.h"
#include "ui.h"
#include "util.h"
#include "auth.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int authLogin(UserNode* userHead,
    UserNode** currentUser,
    const char* email,
    const char* password) {//登录处理
    int result = isValidEmail(email);
    if (result != 0) {
        return ERR_INVALID_INPUT;
    }
    result = isValidPassword(password);
    if (result != 0) {
        return ERR_INVALID_INPUT;
    }
    UserNode* p = userHead;
    while (p != NULL) {
        if (strcmp(p->email, email) == 0) {//比对邮箱
            if (strcmp(p->password, password) == 0) {//比对密码
                *currentUser = p;
                return ERR_OK;
            } else {
                return ERR_WRONG_PASSWORD;
            }
        }
        p = p->next;
    }

    return ERR_NOT_FOUND;
}

int authRegister(UserNode** userHead,
    UserNode** currentUser,
    const char* email,
    const char* name,
    const char* password) {//注册处理
    int result = isValidEmail(email);
    if (result != 0) {
        return ERR_INVALID_INPUT;
    }
    result = isValidName(name);
    if (result != 0) {
        return ERR_INVALID_INPUT;
    }
    result = isValidPassword(password);
    if (result != 0) {
        return ERR_INVALID_INPUT;
    }
    
    
    int maxId = 0;
    UserNode* p = *userHead;

    while (p != NULL) {
        if (strcmp(p->email, email) == 0)return ERR_DUPLICATE;//邮箱查重
        if (strcmp(p->name, name) == 0)return ERR_DUPLICATE;//名称查重

        if (p->id > maxId)maxId = p->id;//确定目前最大id
        p = p->next;
    }

    int newId = maxId + 1;
    UserNode* newNode = (UserNode*)malloc(sizeof(UserNode));//建立新节点
    if (newNode == NULL) {
        free(newNode);
        return ERR_MEMORY;
    }

    newNode->id = newId; //写入值
    strcpy(newNode->email, email);
    strcpy(newNode->password, password);
    strcpy(newNode->name, name);
    newNode->role = ROLE_USER;
    newNode->next = NULL;

    if (*userHead == NULL) {//接入新节点
        *userHead = newNode;
    } else {
        UserNode* tail = *userHead;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = newNode;
    }

    result = saveUsers(*userHead);//调用fileio写入文件
    if (result != ERR_OK) {
        if (*userHead == newNode) {
            *userHead = NULL;
        } else {
            UserNode* prev = *userHead;//建立一个临时指针
            while (prev->next != newNode) {//找到newNode前节点
                prev = prev->next;
            }
            prev->next = NULL;//把newNode从前一个节点解下来
        }

        free(newNode);//释放建立好的newNode
        return result;
    }

    *currentUser = newNode;
    return ERR_OK;

}

