#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "model.h"
#include "error.h"
#include "fileio.h"

int main(void) {
    SetConsoleOutputCP(CP_UTF8);   /* 输出 UTF-8 */
    SetConsoleCP(CP_UTF8);         /* 输入也算 UTF-8，将来输入中文有用 */
    UserNode* userHead = NULL;
    int result = loadUsers(&userHead);

    if (result != ERR_OK) {
        printf("loadUsers failed: %d\n", result);
    } else {
        for (UserNode* p = userHead; p != NULL; p = p->next) {
            printf("%d | %s | %s | %s\n",
                p->id, p->email, p->name,
                p->role == ROLE_ADMIN ? "管理员" : "普通用户");
        }
    }

    while (userHead != NULL) {
        UserNode* next = userHead->next;
        free(userHead);
        userHead = next;
    }

    return 0;
}