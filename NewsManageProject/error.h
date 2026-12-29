#ifndef ERROR_H
#define ERROR_H

#define ERR_OK              0   //成功
#define ERR_INVALID_INPUT   1   //输入非法
#define ERR_NOT_FOUND       2   //未找到
#define ERR_NO_PERMISSION   3   //无权限
#define ERR_NOT_LOGGED_IN   4   //未登录
#define ERR_INVALID_STATE   5   //状态不允许
#define ERR_DUPLICATE       6   //重复
#define ERR_FILE            7   //文件操作失败
#define ERR_MEMORY          8   //内存分配失败
#define ERR_DATA            9   //数据格式错误
/*
反斜杠后面跟了不是 \、 | 、n 的字符；
行末剩下一个孤立的反斜杠；
字段数量不对；
id 解析失败；
角色文字不是“管理员 / 普通用户”；
字符串长度超出对应数组。
*/
#define ERR_NO_FILE         10  // 数据文件不存在
#define ERR_TIME            11  // 时间获取失败
#define ERR_INPUT           12  //读取用户输入失败
#define ERR_WRONG_PASSWORD  13  //密码错误
#define ERR_OK_QUIT         14  //成功并退出
#endif  
