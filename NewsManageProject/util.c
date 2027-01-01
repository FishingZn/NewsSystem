#define _CRT_SECURE_NO_WARNINGS
#include "model.h"
#include "error.h"
#include "util.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#define VALID_DATE_COUNT   10   //年月日字符串大小
#define DATA_TIME_COUNT    19   //年月日时间字符串大小

static const int daysInMonth[13];
static int isLeap(int y);



//2026-12-22
int isValidDate(const char* text) {
	if (text == NULL) return ERR_INVALID_INPUT;
	const char* p = text;
	int count = 0;
	while (*p != '\0') {
		if (count == 4 || count == 7) {//判断 -
			if (*p != '-') return ERR_INVALID_INPUT;
		} else {
			if( *p < '0' || *p > '9') return ERR_INVALID_INPUT;
		}
		p++;
		count++;
	}
	if (count != VALID_DATE_COUNT) return ERR_INVALID_INPUT;

	int year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 //转录
		+ (text[2] - '0') * 10 + (text[3] - '0');
	int month = (text[5] - '0') * 10 + (text[6] - '0');
	int day = (text[8] - '0') * 10 + (text[9] - '0');
	  
	if (month < 1 || month > 12) return ERR_INVALID_INPUT;//判断年月日
	int maxDay = daysInMonth[month];
	if (month == 2 && isLeap(year)) maxDay = 29;
	if (day >= 1 && day <= maxDay) {
		return ERR_OK;
	}
	return ERR_INVALID_INPUT;
}

//年月日时间 2026-12-22 13:45:00
int isValidDateTime(const char* text) {
	if (text == NULL) return ERR_INVALID_INPUT;
	const char* p = text;
	int count = 0;
	while (*p != '\0') {
		if (count == 4 || count == 7) {//判断 -
			if (*p != '-') return ERR_INVALID_INPUT;
		} else if(count == 10){//判断空格
			if (*p != ' ') return ERR_INVALID_INPUT;
		} else if (count == 13 || count == 16) {//判断 ：
			if (*p != ':') return ERR_INVALID_INPUT;
		}else {
			if (*p < '0' || *p > '9') return ERR_INVALID_INPUT;
		}
		p++;
		count++;
	}
	if (count != DATA_TIME_COUNT) return ERR_INVALID_INPUT;

	int year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 //转录
		+ (text[2] - '0') * 10 + (text[3] - '0');
	int month = (text[5] - '0') * 10 + (text[6] - '0');
	int day = (text[8] - '0') * 10 + (text[9] - '0');
	int hour = (text[11] - '0') * 10 + (text[12] - '0');
	int min = (text[14] - '0') * 10 + (text[15] - '0');
	int second = (text[17] - '0') * 10 + (text[18] - '0');

	if (month < 1 || month > 12) return ERR_INVALID_INPUT;//判断年月日
	int maxDay = daysInMonth[month];
	if (month == 2 && isLeap(year)) maxDay = 29;
	if(day < 1 || day > maxDay)return ERR_INVALID_INPUT;
	if (hour >= 0 && hour <= 23 &&
		min >= 0 && min <= 59 &&
		second >= 0 && second <= 59) {
		return ERR_OK;
	}
	return ERR_INVALID_INPUT;
}

//转义年月日并加上当前时间
int getCurrentTime(char* buf, int size) {
	if (buf == NULL || size < DATA_TIME_COUNT + 1) {  // 至少 20
		return ERR_INVALID_INPUT;
	}
	time_t now;
	struct tm* lt;
	size_t n;

	now = time(NULL);
	if (now == (time_t)-1) return ERR_TIME;// time() 本身失败

	lt = localtime(&now);
	if (lt == NULL)return ERR_TIME;

	n = strftime(buf, (size_t)size, "%Y-%m-%d %H:%M:%S", lt);
	if (n != DATA_TIME_COUNT) {
		return ERR_TIME;   // 失败：缓冲不够或参数错
	}
	return ERR_OK;

}

//检验邮箱格式
int isValidEmail(const char* text) {
	if (text == NULL || strlen(text) > EMAIL_LEN - 1 || text[0] == '\0') {
		return ERR_INVALID_INPUT;
	}

	// 检查空格
	for (const char* p = text; *p != '\0'; p++) {
		if (*p == ' ' || *p == '\t') {
			return ERR_INVALID_INPUT;
		}
	}

	const char* at = strchr(text, '@');//找出所有该字符的位置
	if (at == NULL || at == text || at[1] == '\0') {
		return ERR_INVALID_INPUT;          // 没有 @、@ 在开头或结尾
	}
	if (strchr(at + 1, '@') != NULL) {
		return ERR_INVALID_INPUT;          // 多个 @ 
	}

	const char* dot = strchr(at + 1, '.');
	if (dot == NULL || dot == at + 1 || dot[1] == '\0') {
		return ERR_INVALID_INPUT;          //域名缺少 . 或位置不对 
	}
	return ERR_OK;
}

//检验密码格式
int isValidPassword(const char* text) {
	if (text == NULL || strlen(text) > PASSWORD_LEN - 1 || text[0] == '\0') {
		return ERR_INVALID_INPUT;
	}
	// 检查空格
	for (const char* p = text; *p != '\0'; p++) {
		if (*p == ' ' || *p == '\t') {
			return ERR_INVALID_INPUT;
		}
	}
	return ERR_OK;
}

//检验用户名称格式
int isValidName(const char* text) {
	if (text == NULL || strlen(text) > NAME_LEN - 1 || text[0] == '\0') {
		return ERR_INVALID_INPUT;
	}
	// 检查空格
	for (const char* p = text; *p != '\0'; p++) {
		if (*p == ' ' || *p == '\t') {
			return ERR_INVALID_INPUT;
		}
	}
	return ERR_OK;
}

static const int daysInMonth[13] = {          //月份表
	0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};
static int isLeap(int y) {                   //判断闰年
	return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

//检验标题
int isValidTitle(const char* text) {
	if (text == NULL || strlen(text) >= TITLE_LEN || text[0] == '\0') return ERR_INVALID_INPUT;
	return ERR_OK;
}

//检验正文
int isValidContent(const char* text) {
	if (text == NULL || strlen(text) >= CONTENT_LEN || text[0] == '\0') return ERR_INVALID_INPUT;
	return ERR_OK;
}

//检验评论
int isValidComment(const char* text) {
	if (text == NULL || strlen(text) >= COMMENT_LEN || text[0] == '\0') return ERR_INVALID_INPUT;
	return ERR_OK;
}

//检验新闻类型
int isValidCategory(const char* text, Category* back) {
	if (text == NULL || back == NULL) {
		return ERR_INVALID_INPUT;
	}

	if (strcmp(text, "1") == 0) {
		*back = Category_NOTICE;
	} else if (strcmp(text, "2") == 0) {
		*back = Category_BULLETIN;
	} else if (strcmp(text, "3") == 0) {
		*back = Category_NEWSLETTER;
	} else {
		return ERR_INVALID_INPUT;
	}

	return ERR_OK;
}

//10行新闻页面检验指令“news_x”
int parseIndex(const char* command, int* index) {
	char* end;
	long value;

	if (strncmp(command, "news_", 5) != 0) {
		return ERR_INVALID_INPUT;
	}
	if (command[5] == '\0') {
		return ERR_INVALID_INPUT;
	}

	value = strtol(command + 5, &end, 10);
	if (*end != '\0' || value < 1 || value > 10) {
		return ERR_INVALID_INPUT;
	}

	*index = (int)value;
	return ERR_OK;
}

//转译类型为字符串
char* categoryText(Category c) {
	if (c == Category_NOTICE) {
		return "通知";
	} else if (c == Category_BULLETIN) {
		return "公告";
	} else if (c == Category_NEWSLETTER) {
		return "简讯";
	} else {
		return"未知";
	}
}

char* statusText(NewsStatus c) {
	if (c == NewsStatus_UNDER_REVIEW) {
		return "审核中";
	} else if (c == NewsStatus_PASS) {
		return "已通过";
	} else if (c == NewsStatus_RETURN) {
		return "被退回";
	} else {
		return"未知";
	}
}