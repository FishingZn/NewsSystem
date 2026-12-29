#ifndef NEWS_H
#define NEWS_H

#include "model.h"
#include "error.h"

int publishNews(UserNode* currentUser,NewsNode** newsHead,NewsNode* deletedHead,
    const char* title,
    const char* content,
    Category category);

int reviewNews(NewsNode* newsHead,
    UserNode* currentUser,
    int newsId,
    int decision,
    Category finalCategory);

int modifyNews(NewsNode* newsHead,
    UserNode* currentUser,
    int newsId,
    const char* newTitle,
    const char* newContent,
    Category newCategory);
int deleteNews(NewsNode** newsHead,
    NewsNode** deletedHead,
    UserNode* currentUser,
    int newsId);

int newsChangeCommentCount(NewsNode* newsHead, 
    int newsId,
    int delta);

int countNewsByStatus(NewsNode* head, NewsStatus status);
NewsNode* findNewsById(NewsNode* head, int id);
NewsNode* nextNewsByStatus(NewsNode* p, NewsStatus status);
NewsNode* findNewsByStatusAndIndex(NewsNode* head,NewsStatus status,int targetIndex);


#endif