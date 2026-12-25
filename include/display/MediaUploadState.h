// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
// One multipart file per synchronous HTTP request. This class has no I/O or
// heap; handler alone owns the temporary file. Unsettled state at the end of
// handleClient means parser/handler was interrupted, not a resumable upload.
struct MediaUploadState {
    bool started=false,complete=false,failed=false;
    size_t limit=0,received=0;
    void reset(){started=complete=failed=false;limit=received=0;}
    void start(){reset();started=true;}
    void fail(){complete=false;failed=true;} // keep started to reject second file in same request
    bool canWrite(size_t n)const{
        return started&&!complete&&!failed&&received<=limit&&n<=limit-received;
    }
    bool commitWrite(size_t wanted,size_t actual){
        if(!canWrite(wanted)||actual!=wanted){fail();return false;}
        received+=wanted;return true;
    }
    bool finish(size_t total){
        complete=started&&!failed&&received!=0&&received==total&&received<=limit;
        return complete;
    }
    bool readyToPublish(size_t diskSize)const{
        return started&&complete&&!failed&&received!=0&&diskSize==received;
    }
    bool needsSettlement(bool fileOpen,bool hadError)const{
        return started||complete||failed||fileOpen||hadError;
    }
};
