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

int loadUsers(UserNode** head);//加载用户信息
int saveUsers(UserNode* head);//保存用户信息
static void freeUserList(UserNode* head);//err时清理本次调用所有链表
static void freeNewsList(NewsNode* head);
static void freeCommentList(CommentNode* head);
static int readEscapedField(char* line, char* fields[], int expectedCount);//转义分割提取字符串
static int writeEscapedField(FILE* fp, const char* text);//转义写入字符串
static int parseIntField(const char* text, int min, int max, int* out);//检验并将字符串转换为整形（各种id）




//加载用户信息
int loadUsers(UserNode **head) { //传调用者头指针
	*head = NULL;
	struct UserNode* first, * tail;
	first = NULL;
	tail = NULL; //初始化结构体指针

	FILE* fp = fopen(USER_FILE, "r");  //打开文件，读取模式

	if (fp == NULL) { //如果指针为空，说明找不到或打开失败，返回错误      
		if (errno == ENOENT) { //找不到文件
			return ERR_NO_FILE;
		}else {   //其他原因找不到
			return ERR_FILE;
		}
	}

	char line[LINE_BUF_SIZE];//定义字段数组,转义缓冲区
	char* fields[USER_FIELD_COUNT];//定义字段数组指针，储存分割后字段起始位置

	//开始取值
	while (fgets(line, sizeof(line), fp) != NULL) {
		int id;                       //数据体内变量临时定义
		char email[EMAIL_LEN];
		char name[NAME_LEN];
		char password[PASSWORD_LEN];
		Role role;                

		//去掉行尾换行
		line[strcspn(line, "\r\n")] = '\0';

		//跳过空行
		if (line[0] == '\0') continue;

		//转义分割字符串
		int result = readEscapedField(line, fields, USER_FIELD_COUNT);
		if (result != ERR_OK) {//如果转义失败，说明数据错误，清理门户
			fclose(fp);
			freeUserList(first);
			return result;
		}

		//检验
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

		//录入数据到链表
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
	//结束，再次验证，返回头节点
	if (ferror(fp)) {
		fclose(fp);
		freeUserList(first);
		return ERR_FILE;
	}
	*head = first;
	fclose(fp);
	return ERR_OK;
}

//保存用户信息
int saveUsers(UserNode* head) {
	FILE* fp = fopen(USER_FILE, "w");//启动！！！写入模式
	if (fp == NULL) {
		return ERR_FILE;
	}
	UserNode* p = head;
	while (p != NULL) {
		if (fprintf(fp, "%d", p->id) < 0) {//写入id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		int result = writeEscapedField(fp, p->email); //写入邮箱
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->password); //写入密码
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->name); //写入姓名
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}	
		const char* roleStr = (p->role == ROLE_ADMIN) ? "管理员" : "普通用户"; //根据角色类型选择字符串
		result = writeEscapedField(fp, roleStr); //写入角色
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('\n', fp) == EOF) { //写入换行符
			fclose(fp);
			return ERR_FILE;
		}
		p = p->next;
	}
	fclose(fp);
	return ERR_OK;
}




//加载新闻信息
int loadNews(NewsNode** head) { //传调用者头指针
	*head = NULL;
	struct NewsNode* first, * tail;
	first = NULL;
	tail = NULL; //初始化结构体指针

	FILE* fp = fopen(NEWS_FILE, "r");  //打开文件，读取模式

	if (fp == NULL) { //如果指针为空，说明找不到或打开失败，返回错误      
		if (errno == ENOENT) { //找不到文件
			return ERR_NO_FILE;
		} else {   //其他原因找不到
			return ERR_FILE;
		}
	}

	char line[LINE_BUF_SIZE];//定义字段数组,转义缓冲区
	char* fields[NEWS_FIELD_COUNT];//定义字段数组指针，储存分割后字段起始位置

	//开始取值
	while (fgets(line, sizeof(line), fp) != NULL) {
		int id;                      //新闻id
		int authorId;                //关联用户id
		char title[TITLE_LEN];       //标题
		char content[CONTENT_LEN];   //内容
		Category category;           //类型
		NewsStatus status;           //状态
		char submitTime[TIME_LEN];   //提交时间
		char publishTime[TIME_LEN];  //审核通过时间
		int commentCount;            //评论数量

		//去掉行尾换行
		line[strcspn(line, "\r\n")] = '\0';

		//跳过空行
		if (line[0] == '\0') continue;

		//转义分割字符串
		int result = readEscapedField(line, fields, NEWS_FIELD_COUNT);
		if (result != ERR_OK) {//如果转义失败，说明数据错误，清理门户
			fclose(fp);
			freeNewsList(first);
			return result;
		}

		//检验
		result = parseIntField(fields[0], 1, INT_MAX, &id);//检验id
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}
		result = parseIntField(fields[1], 1, INT_MAX, &authorId);//检验新闻id
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}
		if (fields[2][0] == '\0' || strlen(fields[2]) >= TITLE_LEN) { //检验标题
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(title, fields[2]);
		}
		if (fields[3][0] == '\0' || strlen(fields[3]) >= CONTENT_LEN) { //检验内容
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(content, fields[3]);
		}
		if (fields[4][0] == '\0') { //检验新闻类型
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else if (strcmp(fields[4], "通知") == 0) {
			category = Category_NOTICE;
		} else if (strcmp(fields[4], "公告") == 0) {
			category = Category_BULLETIN;
		} else if (strcmp(fields[4], "简讯") == 0) {
			category = Category_NEWSLETTER;
		} else {
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		}
		if (fields[5][0] == '\0') { //检验新闻状态
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else if (strcmp(fields[5], "审核中") == 0) {
			status = NewsStatus_UNDER_REVIEW;
		} else if (strcmp(fields[5], "已通过") == 0) {
			status = NewsStatus_PASS;
		} else if (strcmp(fields[5], "被退回") == 0) {
			status = NewsStatus_RETURN;
		} else {
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		}
		if (fields[6][0] == '\0' || strlen(fields[6]) >= TIME_LEN) { //检验提交时间
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(submitTime, fields[6]);
		}
		if (fields[7][0] != '\0' && strlen(fields[7]) >= TIME_LEN) { //检验审核通过时间
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(publishTime, fields[7]);
		}
		result = parseIntField(fields[8], 0, INT_MAX, &commentCount);//检验评论数量
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}
		
		//录入数据到链表
		NewsNode* newNode = (NewsNode*)malloc(sizeof(NewsNode));//分配内存
		if (newNode == NULL) { //如果分配失败，说明内存不足
			fclose(fp);
			freeNewsList(first);
			return ERR_MEMORY;
		}

		newNode->id = id;                 //赋值
		newNode->authorId = authorId;
		strcpy(newNode->title, title);
		strcpy(newNode->content, content);
		newNode->category = category;
		newNode->status = status;
		strcpy(newNode->submitTime, submitTime);
		strcpy(newNode->publishTime, publishTime);
		newNode->deleteTime[0] = '\0';
		newNode->deleteBy = 0;
		newNode->commentCount = commentCount;
		newNode->next = NULL;

		if (first == NULL) {        //插进链表
			first = tail = newNode;
		} else {
			tail->next = newNode;
			tail = newNode;
		}
	}
	//结束，再次验证，返回头节点
	if (ferror(fp)) {
		fclose(fp);
		freeNewsList(first);
		return ERR_FILE;
	}
	*head = first;
	fclose(fp);
	return ERR_OK;
}

//保存新闻信息
int saveNews(NewsNode* head) {
	FILE* fp = fopen(NEWS_FILE, "w");//启动！！！写入模式
	if (fp == NULL) {
		return ERR_FILE;
	}
	NewsNode* p = head;
	while (p != NULL) {
		if (fprintf(fp, "%d", p->id) < 0) {//写入id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->authorId) < 0) {//写入authorId
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		int result = writeEscapedField(fp, p->title); //写入标题
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->content); //写入内容
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		const char* category; //类型 
		if (p->category == Category_NOTICE) {
			category = "通知";
		} else if (p->category == Category_BULLETIN) {
			category = "公告";
		} else if (p->category == Category_NEWSLETTER) {
			category = "简讯";
		} else {
			fclose(fp);
			return ERR_DATA;
		}
		result = writeEscapedField(fp, category); //写入
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) { 
			fclose(fp);
			return ERR_FILE;
		}
		const char* statusStr; //状态 
		if (p->status == NewsStatus_UNDER_REVIEW) {
			statusStr = "审核中";
		} else if (p->status == NewsStatus_PASS) {
			statusStr = "已通过";
		} else if (p->status == NewsStatus_RETURN) {
			statusStr = "被退回";
		} else {
			fclose(fp);
			return ERR_DATA;
		}
		result = writeEscapedField(fp, statusStr); //写入
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) { 
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->submitTime); //写入提交时间
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->publishTime); //写入审核通过时间
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->commentCount) < 0) { //写入commentCount
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('\n', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		p = p->next;
	}
	fclose(fp);
	return ERR_OK;
}



//加载被删除新闻信息
int loadDeletedNews(NewsNode** head) { //传调用者头指针
	*head = NULL;
	struct NewsNode* first, * tail;
	first = NULL;
	tail = NULL; //初始化结构体指针

	FILE* fp = fopen(NEWS_DEL_FILE, "r");  //打开文件，读取模式

	if (fp == NULL) { //如果指针为空，说明找不到或打开失败，返回错误      
		if (errno == ENOENT) { //找不到文件
			return ERR_NO_FILE;
		} else {   //其他原因找不到
			return ERR_FILE;
		}
	}

	char line[LINE_BUF_SIZE];//定义字段数组,转义缓冲区
	char* fields[NEWS_DEL_FIELD_COUNT];//定义字段数组指针，储存分割后字段起始位置

	//开始取值
	while (fgets(line, sizeof(line), fp) != NULL) {
		int id;                      //新闻id
		int authorId;                //关联用户id
		char title[TITLE_LEN];       //标题
		char content[CONTENT_LEN];   //内容
		Category category;           //类型
		NewsStatus status;           //状态
		char submitTime[TIME_LEN];   //提交时间
		char publishTime[TIME_LEN];  //审核通过时间
		char deleteTime[TIME_LEN];   //删除时间   
		int deleteBy;                //删除者id   
		int commentCount;            //评论数量   

		//去掉行尾换行
		line[strcspn(line, "\r\n")] = '\0';

		//跳过空行
		if (line[0] == '\0') continue;

		//转义分割字符串
		int result = readEscapedField(line, fields, NEWS_DEL_FIELD_COUNT);
		if (result != ERR_OK) {//如果转义失败，说明数据错误，清理门户
			fclose(fp);
			freeNewsList(first);
			return result;
		}

		//检验
		result = parseIntField(fields[0], 1, INT_MAX, &id);//检验id
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}
		result = parseIntField(fields[1], 1, INT_MAX, &authorId);//检验新闻id
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}
		if (fields[2][0] == '\0' || strlen(fields[2]) >= TITLE_LEN) { //检验标题
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(title, fields[2]);
		}
		if (fields[3][0] == '\0' || strlen(fields[3]) >= CONTENT_LEN) { //检验内容
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(content, fields[3]);
		}
		if (fields[4][0] == '\0') { //检验新闻类型
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else if (strcmp(fields[4], "通知") == 0) {
			category = Category_NOTICE;
		} else if (strcmp(fields[4], "公告") == 0) {
			category = Category_BULLETIN;
		} else if (strcmp(fields[4], "简讯") == 0) {
			category = Category_NEWSLETTER;
		} else {
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		}
		if (fields[5][0] == '\0') { //检验新闻状态
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else if (strcmp(fields[5], "审核中") == 0) {
			status = NewsStatus_UNDER_REVIEW;
		} else if (strcmp(fields[5], "已通过") == 0) {
			status = NewsStatus_PASS;
		} else if (strcmp(fields[5], "被退回") == 0) {
			status = NewsStatus_RETURN;
		} else {
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		}
		if (fields[6][0] == '\0' || strlen(fields[6]) >= TIME_LEN) { //检验提交时间
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(submitTime, fields[6]);
		}
		if (fields[7][0] != '\0' && strlen(fields[7]) >= TIME_LEN) { //检验审核通过时间
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(publishTime, fields[7]);
		}
		if (fields[8][0] == '\0' || strlen(fields[8]) >= TIME_LEN) { //检验删除时间
			fclose(fp);
			freeNewsList(first);
			return ERR_DATA;
		} else {
			strcpy(deleteTime, fields[8]);
		}
		result = parseIntField(fields[9], 1, INT_MAX, &deleteBy);//检验删除者id
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}
		result = parseIntField(fields[10], 0, INT_MAX, &commentCount);//检验评论数量
		if (result != ERR_OK) {
			fclose(fp);
			freeNewsList(first);
			return result;
		}

		//录入数据到链表
		NewsNode* newNode = (NewsNode*)malloc(sizeof(NewsNode));//分配内存
		if (newNode == NULL) { //如果分配失败，说明内存不足
			fclose(fp);
			freeNewsList(first);
			return ERR_MEMORY;
		}

		newNode->id = id;                 //赋值
		newNode->authorId = authorId;
		strcpy(newNode->title, title);
		strcpy(newNode->content, content);
		newNode->category = category;
		newNode->status = status;
		strcpy(newNode->submitTime, submitTime);
		strcpy(newNode->publishTime, publishTime);
		strcpy(newNode->deleteTime, deleteTime);
		newNode->deleteBy = deleteBy;
		newNode->commentCount = commentCount;
		newNode->next = NULL;

		if (first == NULL) {        //插进链表
			first = tail = newNode;
		} else {
			tail->next = newNode;
			tail = newNode;
		}
	}
	//结束，再次验证，返回头节点
	if (ferror(fp)) {
		fclose(fp);
		freeNewsList(first);
		return ERR_FILE;
	}
	*head = first;
	fclose(fp);
	return ERR_OK;
}

//保存被删除新闻信息
int saveDeletedNews(NewsNode* head) {
	FILE* fp = fopen(NEWS_DEL_FILE, "w");//启动！！！写入模式
	if (fp == NULL) {
		return ERR_FILE;
	}
	NewsNode* p = head;
	while (p != NULL) {
		if (fprintf(fp, "%d", p->id) < 0) {//写入id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->authorId) < 0) {//写入authorId
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		int result = writeEscapedField(fp, p->title); //写入标题
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->content); //写入内容
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		const char* category; //类型 转义
		if (p->category == Category_NOTICE) {
			category = "通知";
		} else if (p->category == Category_BULLETIN) {
			category = "公告";
		} else if (p->category == Category_NEWSLETTER) {
			category = "简讯";
		} else {
			fclose(fp);
			return ERR_DATA;
		}
		result = writeEscapedField(fp, category); //写入类型
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		const char* statusStr; //状态 转义
		if (p->status == NewsStatus_UNDER_REVIEW) {
			statusStr = "审核中";
		} else if (p->status == NewsStatus_PASS) {
			statusStr = "已通过";
		} else if (p->status == NewsStatus_RETURN) {
			statusStr = "被退回";
		} else {
			fclose(fp);
			return ERR_DATA;
		}
		result = writeEscapedField(fp, statusStr); //写入状态
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->submitTime); //写入提交时间
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->publishTime); //写入审核通过时间
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->deleteTime); //写入删除时间
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->deleteBy) < 0) {//写入删除者id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->commentCount) < 0) { //写入commentCount
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('\n', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		p = p->next;
	}
	fclose(fp);
	return ERR_OK;
}



//加载评论信息
int loadComments(CommentNode** head) { //传调用者头指针
	*head = NULL;
	struct CommentNode* first, * tail;
	first = NULL;
	tail = NULL; //初始化结构体指针

	FILE* fp = fopen(COMMENT_FILE, "r");  //打开文件，读取模式

	if (fp == NULL) { //如果指针为空，说明找不到或打开失败，返回错误      
		if (errno == ENOENT) { //找不到文件
			return ERR_NO_FILE;
		} else {   //其他原因找不到
			return ERR_FILE;
		}
	}

	char line[LINE_BUF_SIZE];//定义字段数组,转义缓冲区
	char* fields[COMMENT_FIELD_COUNT];//定义字段数组指针，储存分割后字段起始位置

	//开始取值
	while (fgets(line, sizeof(line), fp) != NULL) {
		int id;                      //评论id
		int newsId;                  //关联新闻id
		int userId;                  //关联用户id 
		char content[COMMENT_LEN];   //内容
		char time[TIME_LEN];         //评论时间

		//去掉行尾换行
		line[strcspn(line, "\r\n")] = '\0';

		//跳过空行
		if (line[0] == '\0') continue;

		//转义分割字符串
		int result = readEscapedField(line, fields, COMMENT_FIELD_COUNT);
		if (result != ERR_OK) {//如果转义失败，说明数据错误，清理门户
			fclose(fp);
			freeCommentList(first);
			return result;
		}

		//检验
		result = parseIntField(fields[0], 1, INT_MAX, &id);//检验id
		if (result != ERR_OK) {
			fclose(fp);
			freeCommentList(first);
			return result;
		}
		result = parseIntField(fields[1], 1, INT_MAX, &newsId);//检验新闻id
		if (result != ERR_OK) {
			fclose(fp);
			freeCommentList(first);
			return result;
		}
		result = parseIntField(fields[2], 1, INT_MAX, &userId);//检验用户id
		if (result != ERR_OK) {
			fclose(fp);
			freeCommentList(first);
			return result;
		}
		if (fields[3][0] == '\0' || strlen(fields[3]) >= COMMENT_LEN) { //检验评论内容
			fclose(fp);
			freeCommentList(first);
			return ERR_DATA;
		} else {
			strcpy(content, fields[3]);
		}
		if (fields[4][0] == '\0' || strlen(fields[4]) >= TIME_LEN) { //检验评论时间
			fclose(fp);
			freeCommentList(first);
			return ERR_DATA;
		} else {
			strcpy(time, fields[4]);
		}
		
		//录入数据到链表
		CommentNode* newNode = (CommentNode*)malloc(sizeof(CommentNode));//分配内存
		if (newNode == NULL) { //如果分配失败，说明内存不足
			fclose(fp);
			freeCommentList(first);
			return ERR_MEMORY;
		}

		newNode->id = id;                 //赋值
		newNode->newsId = newsId;
		newNode->userId = userId;
		strcpy(newNode->content, content);
		strcpy(newNode->time, time);
		newNode->next = NULL;

		if (first == NULL) {        //插进链表
			first = tail = newNode;
		} else {
			tail->next = newNode;
			tail = newNode;
		}
	}
	//结束，再次验证，返回头节点
	if (ferror(fp)) {
		fclose(fp);
		freeCommentList(first);
		return ERR_FILE;
	}
	*head = first;
	fclose(fp);
	return ERR_OK;
}

//保存评论信息
int saveComments(CommentNode* head) {
	FILE* fp = fopen(COMMENT_FILE, "w");//启动！！！写入模式
	if (fp == NULL) {
		return ERR_FILE;
	}
	CommentNode* p = head;
	while (p != NULL) {
		if (fprintf(fp, "%d", p->id) < 0) {//写入id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->newsId) < 0) {//写入新闻id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		if (fprintf(fp, "%d", p->userId) < 0) {//写入用户id
			fclose(fp);
			return ERR_FILE;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		int result = writeEscapedField(fp, p->content); //写入内容
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('|', fp) == EOF) {//写入分隔符
			fclose(fp);
			return ERR_FILE;
		}
		result = writeEscapedField(fp, p->time); //写入评论时间
		if (result != ERR_OK) {
			fclose(fp);
			return result;
		}
		if (fputc('\n', fp) == EOF) {
			fclose(fp);
			return ERR_FILE;
		}
		
		p = p->next;
	}
	fclose(fp);
	return ERR_OK;
}




//data err时清理本次调用所有链表 用户
static void freeUserList(UserNode* head) {
	while (head != NULL) {
		UserNode* next = head->next;
		free(head);
		head = next;
	}
}

//data err时清理本次调用所有链表 新闻
static void freeNewsList(NewsNode* head) {
	while (head != NULL) {
		NewsNode* next = head->next;
		free(head);
		head = next;
	}
}

//data err时清理本次调用所有链表 评论
static void freeCommentList(CommentNode* head) {
	while (head != NULL) {
		NewsNode* next = head->next;
		free(head);
		head = next;
	}
}


//转义分割读入字符串
static int readEscapedField(char* line, char* fields[], int expectedCount) {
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

//转义写入字符串
static int writeEscapedField(FILE* fp, const char* text) {
	const char* src = text;
	while (*src != '\0') {
		switch (*src) {
		case '\\':
			if (fputc('\\', fp) == EOF) return ERR_FILE;
			if (fputc('\\', fp) == EOF) return ERR_FILE;
			src++;
			break;
		case '|':
			if (fputc('\\', fp) == EOF) return ERR_FILE;
			if (fputc('|', fp) == EOF) return ERR_FILE;
			src++;
			break;
		case '\n':
			if (fputc('\\', fp) == EOF) return ERR_FILE;
			if (fputc('n', fp) == EOF) return ERR_FILE;
			src++;
			break;
		default:
			if (fputc(*src, fp) == EOF) return ERR_FILE;
			src++;
		}
	}
	return ERR_OK;
}

//检验并将字符串转换为整形（各种id）
static int parseIntField(const char* text, int min, int max, int* out) {  
	char* end;
	errno = 0;
	long value = strtol(text, &end, 10);
	if (text[0] == '\0' || *end != '\0' || errno == ERANGE || value < min || value > max) {
		return ERR_DATA;
	}
	*out = (int)value;  //返回整形
	return ERR_OK;
}

