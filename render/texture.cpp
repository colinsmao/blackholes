/*******************************************************************
** This code is part of Breakout.
**
** Breakout is free software: you can redistribute it and/or modify
** it under the terms of the CC BY 4.0 license as published by
** Creative Commons, either version 4 of the License, or (at your
** option) any later version.
******************************************************************/
#include <iostream>

#include "texture.h"

#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include "tiffio.h"

int hasABGR = 0;

Texture2D::Texture2D()
        : Width(0), Height(0), Internal_Format(GL_RGB), Image_Format(GL_RGB), Wrap_S(GL_REPEAT), Wrap_T(GL_REPEAT),
          Filter_Min(GL_LINEAR), Filter_Max(GL_LINEAR) {
    glGenTextures(1, &this->ID);
}

void Texture2D::Bind() const {
    glBindTexture(GL_TEXTURE_2D, this->ID);
}

void Texture2D::Generate(unsigned int width, unsigned int height, unsigned char *data) {
    this->Width = width;
    this->Height = height;
    // create Texture
    glBindTexture(GL_TEXTURE_2D, this->ID);
    glTexImage2D(GL_TEXTURE_2D, 0, this->Internal_Format, width, height, 0, this->Image_Format, GL_UNSIGNED_BYTE, data);
    // set Texture wrap and filter modes
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, this->Wrap_S);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, this->Wrap_T);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, this->Filter_Min);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, this->Filter_Max);
    // unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);
}

Texture2D Texture2D::loadTextureFromFile(const char *file, bool alpha) {
    // create texture object
    Texture2D texture;
    if (alpha) {
        texture.Internal_Format = GL_RGBA;
        texture.Image_Format = GL_RGBA;
    }
    // load image
    int width, height, nrChannels;
    unsigned char *data = stbi_load(file, &width, &height, &nrChannels, 0);
    // now generate texture
    texture.Generate(width, height, data);
    // and finally free image data
    stbi_image_free(data);
    return texture;
}

Texture2D Texture2D::loadTextureFromTIFF(const char *file, bool alpha) {
    /*
    // https://users.cs.northwestern.edu/~ago820/cs351/readTif.html
    TIFFRGBAImage img;
    unsigned int *raster;

    Texture2D texture;
    if (alpha) {
        texture.Internal_Format = GL_RGBA;
        texture.Image_Format = GL_RGBA;
    }

    size_t npixels;

    TIFF *tif;
    char emsg[1024];

    glBindTexture(GL_TEXTURE_2D, texture.ID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    tif = TIFFOpen(file, "r");
    if (!tif){
        fprintf(stderr, "tif == NULL\n");
        std::exit(1);
    }
    if (TIFFRGBAImageBegin(&img, tif, 0, emsg)) {
        npixels = img.width * img.height;
        raster = (unsigned int *) _TIFFmalloc(npixels*sizeof(unsigned int));
        if (raster) {
            if (TIFFRGBAImageGet(&img, raster, img.width, img.height) == 0) {
                TIFFError(file, emsg);
                std::exit(1);
            }
        }
        TIFFRGBAImageEnd(&img);
        fprintf(stderr, "Read image %s (%d x %d)\n", file, img.width, img.height);
    }
    else {
        TIFFError(file, emsg);
        std::exit(1);
    }

    // code based upon
    // http://www.opengl.org/developers/code/mjktips/libtiff/showtiff.c

    // If cannot directly display ABGR format, we need to reverse the component
    // ordering in each pixel. :-(
    if (!hasABGR) {
        int i;

        for (i = 0; i < npixels; i++) {
            unsigned char *cp = (unsigned char *) &raster[i];
            int t;

            t = cp[3];
            cp[3] = cp[0];
            cp[0] = t;
            t = cp[2];
            cp[2] = cp[1];
            cp[1] = t;
        }
    }

    unsigned char *data;
    // std::memcpy(data, (unsigned char*( ==&raster)
    texture.Generate(img.width, img.height, (unsigned char*) raster);

    return texture;
    */
}

TextureCube::TextureCube()
        : Width(0), Internal_Format(GL_RGB), Image_Format(GL_RGB),
          Wrap_S(GL_CLAMP_TO_EDGE), Wrap_T(GL_CLAMP_TO_EDGE), Wrap_R(GL_CLAMP_TO_EDGE),
          Filter_Min(GL_LINEAR), Filter_Max(GL_LINEAR) {
    glGenTextures(1, &this->ID);
}

void TextureCube::Bind() const {
    glBindTexture(GL_TEXTURE_CUBE_MAP, this->ID);
}

TextureCube TextureCube::loadCubeMapFromFile(std::vector<std::string> faces, bool alpha) {
    // create texture object
    TextureCube texture;
    if (alpha) {
        texture.Internal_Format = GL_RGBA;
        texture.Image_Format = GL_RGBA;
    }

    glBindTexture(GL_TEXTURE_CUBE_MAP, texture.ID);

    // load images and generate textures
    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++) {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data) {
            texture.Width = width;
            if (width != height) {
                std::cout << "Cubemap texture at path: " << faces[i] << "is not square." << std::endl;
            }
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, texture.Internal_Format, width, height, 0, texture.Image_Format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        } else {
            std::cout << "Cubemap texture failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    // set Texture wrap and filter modes
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, texture.Wrap_S);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, texture.Wrap_T);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, texture.Wrap_R);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, texture.Filter_Min);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, texture.Filter_Max);
    // unbind texture
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    return texture;
}

