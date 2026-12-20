#include "fileio.h"
#include "model.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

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

//加载用户数据
int loadUsers(UserNode **head) {       //传调用者头指针
	*head = NULL;
	struct UserNode *first, *tail;
	first = NULL;
	tail = NULL;                       //初始化结构体指针

	FILE* fp = fopen(USER_FILE, "r");  //打开文件

	//如果指针为空，说明找不到或打开失败，返回错误
	if (fp == NULL) {                      
		if (errno == ENOENT) {					//找不到文件
			return ERR_NO_FILE;
		}else {                                 //其他原因找不到
			return ERR_FILE;
		}
	}

	char line[LINE_BUF_SIZE];
	char* fields[USER_FIELD_COUNT];   //定义字段数组
	//开始取值
	while (fgets(line, sizeof(line), fp) != NULL) {
		line[strcspn(line, "\r\n")] = '\0';		//去掉行尾换行
		
		if (line[0] == '\0') continue;          //跳过空行
		//执行转义
		int result = splitLine(line, fields, USER_FIELD_COUNT);
		if (result != ERR_OK) {                 //如果转义失败，说明数据错误，清理门户
			fclose(fp);
			freeUserList(first);
			return result;
		}
	}
}

static int splitLine(char* line, char* fields[], int expectedCount) {  //转义分割字符串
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