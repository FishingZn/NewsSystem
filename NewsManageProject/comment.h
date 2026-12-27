#ifndef COMMENT_H
#define COMMENT_H

#include "model.h"
#include "error.h"

int addComment(CommentNode** commentHead,
    NewsNode* newsHead,
    UserNode* currentUser,
    int newsId,
    const char* content);
#endif
