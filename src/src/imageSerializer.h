#ifndef FILEWRITER_H
#define FILEWRITER_H

#include "job.h"
#include <iostream>

class ImageSerializer {
public:
    virtual void renderToFile(std::ostream& out, int width, int height) = 0;
private:
    virtual void writeHeader(std::ostream& out, int width, int height) = 0;
};


#endif //FILEWRITER_H
