#include "../Header/Crosshair.h"

Crosshair::Crosshair(float size) : size(size) {
    // Horizontal and vertical lines forming a +
    float vertices[] = {
        // Horizontal line
        -size, 0.0f,
         size, 0.0f,
        // Vertical line
         0.0f, -size,
         0.0f,  size
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

Crosshair::~Crosshair() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}

void Crosshair::draw(unsigned int shaderProgram) {
    glUseProgram(shaderProgram);
    glUniform2f(glGetUniformLocation(shaderProgram, "uOffset"), 0.0f, 0.0f);
    glUniform4f(glGetUniformLocation(shaderProgram, "uColor"), 1.0f, 1.0f, 1.0f, 0.8f);
    glUniform2f(glGetUniformLocation(shaderProgram, "uSize"), 1.0f, 1.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "uUseTexture"), 0);

    glBindVertexArray(VAO);
    glLineWidth(2.0f);
    glDrawArrays(GL_LINES, 0, 4);
    glLineWidth(1.0f);
    glBindVertexArray(0);
}
