#ifndef FILEIO_H
#define FILEIO_H

#include "model.h"
#include "error.h"

int loadUsers(UserNode** head);       //用户数据读取
int saveUsers(UserNode* head);        //用户数据储存
int loadNews(NewsNode** head);        //新闻加载
int saveNews(NewsNode* head);         //新闻保存
int loadDeletedNews(NewsNode** head); //新闻删除加载
int saveDeletedNews(NewsNode* head);  //新闻删除保存
int loadComments(CommentNode** head); //评论加载
int saveComments(CommentNode* head);  //评论保存

#endif
