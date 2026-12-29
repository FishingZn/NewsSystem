#ifndef MODEL_H
#define MODEL_H

#define EMAIL_LEN 100     //邮箱长度
#define NAME_LEN 50       //名称长度
#define PASSWORD_LEN 64   //密码长度
#define TITLE_LEN 100     //标题长度
#define CONTENT_LEN 4000  //正文长度
#define COMMENT_LEN 500   //评论长度
#define TIME_LEN 20       //时间长度

//角色枚举
typedef enum {           
	ROLE_ADMIN = 0,     //管理员
	ROLE_USER = 1       //用户
}Role;

//新闻状态枚举
typedef enum {
	NewsStatus_UNDER_REVIEW = 0, //审核中
	NewsStatus_PASS = 1,         //已通过
	NewsStatus_RETURN = 2        //被退回
}NewsStatus;

//新闻分类枚举
typedef enum {
	Category_NOTICE = 0,      //通知
	Category_BULLETIN = 1,    //公告
	Category_NEWSLETTER = 2,  //简讯
	Category_NONE = 3         //无
}Category;

//用户链表
typedef struct UserNode {
	int id;                       //用户id
	char email[EMAIL_LEN];        //邮箱
	char password[PASSWORD_LEN];  //密码
	char name[NAME_LEN];          //名称
	Role role;                    //角色
	struct UserNode* next;        //下一个用户
}UserNode;

//新闻列表
typedef struct NewsNode {
	int id;                      //新闻id     1
	int authorId;                //关联用户id 2
	char title[TITLE_LEN];       //标题       3
	char content[CONTENT_LEN];   //内容       4 
	Category category;           //类型       5
	NewsStatus status;           //状态       6
	char submitTime[TIME_LEN];   //提交时间   7
	char publishTime[TIME_LEN];  //审核通过时间8
	char deleteTime[TIME_LEN];   //删除时间   9 
	int deleteBy;                //删除者id   10
	int commentCount;            //评论数量   11
	struct NewsNode* next;       //下一个新闻 
}NewsNode;

//评论列表
typedef struct CommentNode {
	int id;                      //评论id
	int newsId;                  //关联新闻id
	int userId;                  //关联用户id 
	char content[COMMENT_LEN];   //内容
	char time[TIME_LEN];         //评论时间
	struct CommentNode* next;    //下一个评论
}CommentNode;

typedef struct {
	int page;
	int pageSize;
} PageState;

#endif