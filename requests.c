#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "helper.h"
#include "requests.h"
#include "buffer.h"
#include "parson.h"
#include <stdbool.h>

char *compute_get_request(char *host, char *url, char *query_params, int isAuth, char *jwt,
                            char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    if (query_params != NULL) {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "GET %s HTTP/1.1", url);
    }

    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    if (cookies != NULL) {
        sprintf(line, "Cookie: ");

        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i != cookies_count - 1) {
                strcat(line, "; ");
            }
        }

        compute_message(message, line);
    }

    if (isAuth) {
        sprintf(line, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "\r\n");
    return message;
}

char *compute_post_request(char *host, char *url, char* content_type, char **body_data, int isAuth, char *jwt,
                            int body_data_fields_count, char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(LINELEN, sizeof(char));

    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(message, line);
    
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    if (content_type != NULL) {
        sprintf(line, "Content-Type: %s", content_type);
        compute_message(message, line);
    }

    if (body_data != NULL) {
        for (int i = 0; i < body_data_fields_count; i++) {
            strcat(body_data_buffer, body_data[i]);
            if (i != body_data_fields_count - 1) {
                strcat(body_data_buffer, "&");
            }
        }
        sprintf(line, "Content-Length: %lu", strlen(body_data_buffer));
        compute_message(message, line);
    }

    if (cookies != NULL) {
        sprintf(line, "Cookie: ");

        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i != cookies_count - 1) {
                strcat(line, "; ");
            }
        }

        compute_message(message, line);
    }

    if (isAuth) {
        sprintf(line, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "");

    memset(line, 0, LINELEN);
    strcat(message, body_data_buffer);

    free(line);
    return message;
}

char *compute_delete_request(char *host, char *url, char *query_params, int isAuth, char *jwt,
                             char **cookies, int cookies_count) {
    char *message = calloc(BUFLEN, sizeof(char));
    char *line    = calloc(LINELEN, sizeof(char));

    if (query_params != NULL) {
        sprintf(line, "DELETE %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "DELETE %s HTTP/1.1", url);
    }
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    if (cookies != NULL && cookies_count > 0) {
        sprintf(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1) {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }

    if (isAuth) {
        sprintf(line, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "\r\n");

    free(line);
    return message;
}

char *compute_put_request(char *host, char *url, char* content_type,
                          char **body_data, int body_data_fields_count,
                          int isAuth, char *jwt,
                          char **cookies, int cookies_count) {
    char *message = calloc(BUFLEN, sizeof(char));
    char *line    = calloc(LINELEN, sizeof(char));
    char *body_buf = calloc(LINELEN, sizeof(char));

    sprintf(line, "PUT %s HTTP/1.1", url);
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    if (content_type) {
        sprintf(line, "Content-Type: %s", content_type);
        compute_message(message, line);
    }

    for (int i = 0; i < body_data_fields_count; i++) {
        strcat(body_buf, body_data[i]);
        if (i < body_data_fields_count - 1) {
            strcat(body_buf, "&");
        }
    }
    sprintf(line, "Content-Length: %lu", strlen(body_buf));
    compute_message(message, line);

    if (cookies && cookies_count > 0) {
        sprintf(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1) strcat(line, "; ");
        }
        compute_message(message, line);
    }

    if (isAuth) {
        sprintf(line, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "");
    strcat(message, body_buf);

    free(line);
    free(body_buf);
    return message;
}

