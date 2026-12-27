#ifndef UTIL_H
#define UTIL_H

#include "model.h"
#include "error.h"

int isValidDate(const char* text);          //合法返回 1，非法返回 0 
int isValidDateTime(const char* text);      
int getCurrentTime(char* buf, int size);    //成功返回 ERR_OK，失败返回错误码 
int isValidEmail(const char* text);               
int isValidPassword(const char* text);
int isValidName(const char* text);
int isValidTitle(const char* text);
int isValidContent(const char* text);
int isValidCategory(const char* text, Category *back);
int parseIndex(const char* command, int* index);
const char* categoryText(Category c);
int isValidComment(const char* text);

#endif