// SPDX-License-Identifier: GPL-3.0-only
#include "remote_tls.hpp"
#include "mbedtls/ssl.h"
#include "mbedtls/version.h"
#include "psa/crypto.h"
#include "esp_random.h"
#include "esp_log.h"
#include "lwip/sockets.h"
#include <cerrno>
namespace {
mbedtls_ssl_config config;
mbedtls_ssl_context session;
bool configured=false, connected=false;
int peer=-1;
const int suites[]={MBEDTLS_TLS_PSK_WITH_AES_128_GCM_SHA256,0};
const unsigned char identity[]="vega";
int transmit(void*,const unsigned char* data,size_t len){
    auto n=send(peer,data,len,0);
    if(n<0)return errno==EAGAIN||errno==EWOULDBLOCK?MBEDTLS_ERR_SSL_WANT_WRITE:MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    return int(n);
}
int receive(void*,unsigned char* data,size_t len){
    auto n=recv(peer,data,len,0);
    if(n<0)return errno==EAGAIN||errno==EWOULDBLOCK?MBEDTLS_ERR_SSL_WANT_READ:MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    return int(n);
}
#if MBEDTLS_VERSION_MAJOR < 4
int random_bytes(void*,unsigned char* data,size_t len){esp_fill_random(data,len);return 0;}
#endif
bool retry(int n){return n==MBEDTLS_ERR_SSL_WANT_READ||n==MBEDTLS_ERR_SSL_WANT_WRITE;}
}
void tls_disconnect(){
    if(connected)mbedtls_ssl_free(&session);
    connected=false;peer=-1;
}
void tls_shutdown(){
    tls_disconnect();
    if(configured)mbedtls_ssl_config_free(&config);
    configured=false;
}
bool tls_configure(const uint8_t* key,size_t len){
    tls_shutdown();
    if(psa_crypto_init()!=PSA_SUCCESS)return false;
    mbedtls_ssl_config_init(&config);configured=true;
    int rc=mbedtls_ssl_config_defaults(&config,MBEDTLS_SSL_IS_SERVER,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT);
    if(!rc){
        mbedtls_ssl_conf_min_tls_version(&config,MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_max_tls_version(&config,MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_ciphersuites(&config,suites);
#if MBEDTLS_VERSION_MAJOR < 4
        mbedtls_ssl_conf_rng(&config,random_bytes,nullptr);
#endif
        rc=mbedtls_ssl_conf_psk(&config,key,len,identity,sizeof identity-1);
    }
    if(rc){ESP_LOGW("vega-tls","configuration failed: %d",rc);tls_shutdown();return false;}return true;
}
bool tls_accept(int fd){
    tls_disconnect();
    if(!configured)return false;
    mbedtls_ssl_init(&session);connected=true;peer=fd;
    int rc=mbedtls_ssl_setup(&session,&config);
    if(rc){ESP_LOGW("vega-tls","session setup failed: %d",rc);tls_disconnect();return false;}
    mbedtls_ssl_set_bio(&session,nullptr,transmit,receive,nullptr);
    return true;
}
int tls_handshake(){
    int rc=mbedtls_ssl_handshake(&session);
    if(rc&&!retry(rc))ESP_LOGW("vega-tls","handshake failed: %d",rc);
    return rc==0?1:retry(rc)?0:-1;
}
int tls_read(unsigned char* dst,size_t len){
    int rc=mbedtls_ssl_read(&session,dst,len);
    if(rc<0&&!retry(rc)&&rc!=MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)ESP_LOGW("vega-tls","read failed: %d",rc);
    return rc>0?rc:retry(rc)?0:-1;
}
int tls_write(const char* data,size_t len){
    int rc=mbedtls_ssl_write(&session,reinterpret_cast<const unsigned char*>(data),len);
    if(rc<0&&!retry(rc))ESP_LOGW("vega-tls","write failed: %d",rc);
    return retry(rc)?0:rc;
}
