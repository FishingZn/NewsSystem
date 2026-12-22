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
#define PASS 1
#define FAIL 0

static const int daysInMonth[13] = {          //月份表
	0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};
static int isLeap(int y) {                   //判断闰年
	return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

//2026-12-22
int isValidDate(const char* text) {
	if (text == NULL) return FAIL;
	const char* p = text;
	int count = 0;
	while (*p != '\0') {
		if (count == 4 || count == 7) {//判断 -
			if (*p != '-') return 0;
		} else {
			if( *p < '0' || *p > '9') return FAIL;
		}
		p++;
		count++;
	}
	if (count != VALID_DATE_COUNT) return FAIL;

	int y = (text[0] - '0') * 1000 + (text[1] - '0') * 100 //转录
		+ (text[2] - '0') * 10 + (text[3] - '0');
	int m = (text[5] - '0') * 10 + (text[6] - '0');
	int d = (text[8] - '0') * 10 + (text[9] - '0');
	  
	if (m < 1 || m > 12) return FAIL;//判断年月日
	int maxDay = daysInMonth[m];
	if (m == 2 && isLeap(y)) maxDay = 29;
	return (d >= 1 && d <= maxDay);//正确返回1，错误返回0

}

//年月日时间 2026-12-22 13:45:00
int isValidDateTime(const char* text) {
	if (text == NULL) return FAIL;
	const char* p = text;
	int count = 0;
	while (*p != '\0') {
		if (count == 4 || count == 7) {//判断 -
			if (*p != '-') return FAIL;
		} else if(count == 10){//判断空格
			if (*p != ' ') return FAIL;
		} else if (count == 13 || count == 16) {//判断 ：
			if (*p != ':') return FAIL;
		}else {
			if (*p < '0' || *p > '9') return FAIL;
		}
		p++;
		count++;
	}
	if (count != DATA_TIME_COUNT) return FAIL;

	int y = (text[0] - '0') * 1000 + (text[1] - '0') * 100 //转录
		+ (text[2] - '0') * 10 + (text[3] - '0');
	int m = (text[5] - '0') * 10 + (text[6] - '0');
	int d = (text[8] - '0') * 10 + (text[9] - '0');
	int h = (text[11] - '0') * 10 + (text[12] - '0');
	int min = (text[14] - '0') * 10 + (text[15] - '0');
	int s = (text[17] - '0') * 10 + (text[18] - '0');

	if (m < 1 || m > 12) return FAIL;//判断年月日
	int maxDay = daysInMonth[m];
	if (m == 2 && isLeap(y)) maxDay = 29;
	if(d < 1 || d > maxDay)return FAIL;
	if (h >= 0 && h <= 23 &&
		min >= 0 && min <= 59 &&
		s >= 0 && s <= 59) {
		return PASS;
	}
	return FAIL;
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