#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <iostream>
#include <vector>
#include <cmath>

const float PI     = 3.14159265359f;
const int   W      = 800;
const int   H      = 600;
const float ASPECT = (float)W / H;

const char* vertSrc = R"(
#version 430 core
layout(location = 0) in vec2 aPos;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char* fragSrc = R"(
#version 430 core
out vec4 FragColor;
uniform vec4 uColor;
void main() {
    FragColor = uColor;
}
)";

GLuint criarShader(const char* v, const char* f) {
    GLuint vert = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vert, 1, &v, nullptr);
    glCompileShader(vert);
    GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(frag, 1, &f, nullptr);
    glCompileShader(frag);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);
    glDeleteShader(vert);
    glDeleteShader(frag);
    return prog;
}

GLuint criarVAO(const std::vector<float>& vertices) {
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 vertices.size() * sizeof(float),
                 vertices.data(),
                 GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    return VAO;
}

std::vector<float> gerarCirculo(float cx, float cy, float r, int n = 128) {
    std::vector<float> v;
    v.push_back(cx); v.push_back(cy);
    for (int i = 0; i <= n; i++) {
        float a = 2.0f * PI * i / n;
        v.push_back(cx + (r / ASPECT) * cosf(a));
        v.push_back(cy + r * sinf(a));
    }
    return v;
}

std::vector<float> marcharRaio(
    glm::vec2 pos, glm::vec2 dir,
    glm::vec2 bh,  float rs,
    int maxStep,   float dt)
{
    std::vector<float> v;
    glm::vec2 vel = glm::normalize(dir);
    for (int i = 0; i < maxStep; i++) {
        v.push_back(pos.x);
        v.push_back(pos.y);
        glm::vec2 toBH = bh - pos;
        float dist = glm::length(toBH);
        if (dist <= rs) break;
        glm::vec2 accel = (toBH / dist) * (rs / (dist * dist));
        vel += accel * dt;
        vel  = glm::normalize(vel);
        pos += vel * dt;
        if (pos.x >  1.3f || pos.x < -1.3f ||
            pos.y >  1.1f || pos.y < -1.1f) break;
    }
    return v;
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(W, H, "Buraco Negro", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    glewInit();

    GLuint shader  = criarShader(vertSrc, fragSrc);
    GLint colorLoc = glGetUniformLocation(shader, "uColor");

    float     rs    = 0.20f;
    glm::vec2 bhPos = {0.0f, 0.0f};

    // Círculos — estáticos
    auto haloVerts = gerarCirculo(bhPos.x, bhPos.y, 0.28f);
    auto burVerts  = gerarCirculo(bhPos.x, bhPos.y, rs);
    GLuint haloVAO = criarVAO(haloVerts);
    GLuint burVAO  = criarVAO(burVerts);

    // Raios — calculados uma vez, guardados na GPU
    int numRaios = 15;
    std::vector<GLuint> rayVAOs;
    std::vector<int>    rayCounts;

    for (int i = 0; i < numRaios; i++) {
        float y = -0.9f + 1.8f * i / (numRaios - 1);
        auto path = marcharRaio({-1.1f, y}, {1.0f, 0.0f},
                                 bhPos, rs, 4000, 0.003f);
        rayVAOs.push_back(criarVAO(path));
        rayCounts.push_back((int)(path.size() / 2));
    }

    // Animação — progresso de 0.0 a 1.0
    float progress = 0.0f;        // onde estamos na animação
    float velocidade = 0.4f;      // 0.4 = atravessa a tela em ~2.5 segundos
    double anterior = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Calcula quanto tempo passou desde o último frame
        double agora = glfwGetTime();
        float  delta = (float)(agora - anterior);
        anterior = agora;

        // Avança o progresso com base no tempo real
        progress += velocidade * delta;

        // Quando chega ao fim, reinicia — cria o loop da animação
        if (progress > 1.0f) progress = 0.0f;

        glClearColor(0.02f, 0.02f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shader);

        // Desenha cada raio até o ponto atual do progresso
        glUniform4f(colorLoc, 1.0f, 0.95f, 0.4f, 1.0f);
        for (int i = 0; i < numRaios; i++) {
            // Quantos pontos desenhar: progresso × total
            int drawCount = (int)(progress * rayCounts[i]);

            // GL_LINE_STRIP precisa de pelo menos 2 pontos para desenhar
            if (drawCount < 2) continue;

            glBindVertexArray(rayVAOs[i]);
            glDrawArrays(GL_LINE_STRIP, 0, drawCount);
        }

        // Halo e buraco negro por cima
        glUniform4f(colorLoc, 1.0f, 0.5f, 0.1f, 1.0f);
        glBindVertexArray(haloVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)(haloVerts.size() / 2));

        glUniform4f(colorLoc, 0.0f, 0.0f, 0.0f, 1.0f);
        glBindVertexArray(burVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)(burVerts.size() / 2));

        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}