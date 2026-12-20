#define _CRT_SECURE_NO_WARNINGS
#include "fileio.h"
#include "model.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#define USER_FIELD_COUNT          5       //用户文件字段数
#define NEWS_FIELD_COUNT          9       //新闻文件字段数
#define NEWS_DEL_FIELD_COUNT      11      //新闻删除记录字段数
#define COMMENT_FIELD_COUNT       5       //评论文件字段数
#define LINE_BUF_SIZE             16384   //每行最长字符串大小

#define USER_FILE       "user.txt"
#define NEWS_FILE       "news.txt"
#define NEWS_DEL_FILE   "news_del.txt"
#define COMMENT_FILE    "comment.txt"

static void freeUserList(UserNode* head) {//data err时清理本次调用所有链表
	while (head != NULL) {
		UserNode* next = head->next;
		free(head);
		head = next;
	}
}

static int splitLine(char* line, char* fields[], int expectedCount);
static int parseIntField(const char* text, int min, int max, int* out);

//加载用户数据
int loadUsers(UserNode **head) { //传调用者头指针
	*head = NULL;
	struct UserNode* first, * tail;
	first = NULL;
	tail = NULL; //初始化结构体指针

	FILE* fp = fopen(USER_FILE, "r");  //打开文件

	if (fp == NULL) { //如果指针为空，说明找不到或打开失败，返回错误      
		if (errno == ENOENT) { //找不到文件
			return ERR_NO_FILE;
		}else {   //其他原因找不到
			return ERR_FILE;
		}
	}

	char line[LINE_BUF_SIZE];
	char* fields[USER_FIELD_COUNT];//定义字段数组

	while (fgets(line, sizeof(line), fp) != NULL) {//开始取值

		int id;                       //数据体内变量临时定义
		char email[EMAIL_LEN];
		char name[NAME_LEN];
		char password[PASSWORD_LEN];
		Role role;                

		line[strcspn(line, "\r\n")] = '\0';//去掉行尾换行

		if (line[0] == '\0') continue;//跳过空行

		int result = splitLine(line, fields, USER_FIELD_COUNT);//转义分割字符串
		if (result != ERR_OK) {//如果转义失败，说明数据错误，清理门户
			fclose(fp);
			freeUserList(first);
			return result;
		}

		result = parseIntField(fields[0], 1 , INT_MAX, &id);//检验id
		if (result != ERR_OK) {
			fclose(fp);
			freeUserList(first);
			return result;
		}
		if (fields[1][0] == '\0' || strlen(fields[1]) >= EMAIL_LEN) { //检验邮箱
			fclose(fp);
			freeUserList(first);
			return ERR_DATA;
		} else {
			strcpy(email, fields[1]);
		}
		if (fields[2][0] == '\0' || strlen(fields[2]) >= PASSWORD_LEN) { //检验密码
			fclose(fp);
			freeUserList(first);
			return ERR_DATA;
		} else {
			strcpy(password, fields[2]);
		}
		if (fields[3][0] == '\0' || strlen(fields[3]) >= NAME_LEN) { //检验姓名
			fclose(fp);
			freeUserList(first);
			return ERR_DATA;
		} else {
			strcpy(name, fields[3]);
		}
		if (fields[4][0] == '\0') { //检验角色
			fclose(fp);
			freeUserList(first);
			return ERR_DATA;
		} else if (strcmp(fields[4], "管理员") == 0) {
			role = ROLE_ADMIN;
		} else if (strcmp(fields[4], "普通用户") == 0) {
			role = ROLE_USER;
		} else {
			fclose(fp);
			freeUserList(first);
			return ERR_DATA;
		}

		UserNode* newNode = (UserNode*)malloc(sizeof(UserNode));//分配内存
		if (newNode == NULL) { //如果分配失败，说明内存不足
			fclose(fp);
			freeUserList(first);
			return ERR_MEMORY;
		}

		newNode->id = id;                 //赋值
		strcpy(newNode->email, email);
		strcpy(newNode->password, password);
		strcpy(newNode->name, name);
		newNode->role = role;
		newNode->next = NULL;

		if (first == NULL) {        //插进链表
			first = tail = newNode;
		} else {
			tail->next = newNode;
			tail = newNode;
		}
	}
	if (ferror(fp)) {
		fclose(fp);
		freeUserList(first);
		return ERR_FILE;
	}
	*head = first;
	fclose(fp);
	return ERR_OK;
}





//转义分割字符串
static int splitLine(char* line, char* fields[], int expectedCount) {  
	int r = 0;
	int w = 0;
	int fieldsCount = 1;
	fields[0] = line;
	while (line[r] != '\0') {
		if (line[r] == '\\') {
			r++;
			if (line[r] == '\0') {                //如果转义符后面没有字符，说明数据错误
				return ERR_DATA;
			} else if (line[r] == '\\') {
				line[w] = '\\';
				w++;
				r++;
			} else if (line[r] == '|') {
				line[w] = '|';
				w++;
				r++;
			} else if (line[r] == 'n') {
				line[w] = '\n';
				w++;
				r++;
			} else return ERR_DATA;
		} else if (line[r] == '|') {              //分割字符串
			line[w] = '\0';
			w++;
			fieldsCount++;
			if (fieldsCount > expectedCount) return ERR_DATA; //如果字段数大于预期，说明数据错误
			fields[fieldsCount - 1] = &line[w];
			r++;
		} else {
			line[w] = line[r];
			w++;
			r++;
		}
	}
	line[w] = '\0';
	if (fieldsCount != expectedCount) return ERR_DATA;        //如果字段数不等于预期，说明数据错误
	return ERR_OK;
}

static int parseIntField(const char* text, int min, int max, int* out) {
	char* end;
	errno = 0;
	long value = strtol(text, &end, 10);
	if (text[0] == '\0' || *end != '\0' || errno == ERANGE || value < min || value > max) {
		return ERR_DATA;
	}
	*out = (int)value;
	return ERR_OK;
}