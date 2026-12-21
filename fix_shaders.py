import os

base = r"C:\Users\Hukollko\cornell-room-opengl"

# Читаем текущий main.cpp
with open(os.path.join(base, "main.cpp"), "r", encoding="utf-8") as f:
    content = f.read()

# 1. Обновляем фрагментный шейдер: добавляем использование useMirror, useTransparency, isMirrorWall
old_frag = """    if (useTransparency) {
        FragColor = vec4(result, 0.5);
    } else {
        FragColor = vec4(result, 1.0);
    }"""

new_frag = """    // Зеркальная стена
    float specStr = specularStrength;
    float shin = shininess;
    if (isMirrorWall && currentWallIndex == mirrorWallIndex) {
        specStr = 1.0;
        shin = 128.0;
    }
    
    // Зеркальность объекта
    if (useMirror) {
        specStr = 1.0;
        shin = 128.0;
    }
    
    // Пересчитываем specular с новыми параметрами
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shin);
    vec3 specular = specStr * spec * lightColor;
    
    vec3 finalResult = (ambient + diffuse + specular) * objectColor;
    
    // Light 2
    if (light2Enabled) {
        vec3 lightDir2 = normalize(light2Pos - FragPos);
        float diff2 = max(dot(norm, lightDir2), 0.0);
        vec3 diffuse2 = diff2 * light2Color;
        vec3 reflectDir2 = reflect(-lightDir2, norm);
        float spec2 = pow(max(dot(viewDir, reflectDir2), 0.0), shin);
        vec3 specular2 = specStr * spec2 * light2Color;
        finalResult += (diffuse2 + specular2) * objectColor;
    }
    
    if (useTransparency) {
        FragColor = vec4(finalResult, 0.5);
    } else {
        FragColor = vec4(finalResult, 1.0);
    }"""

content = content.replace(old_frag, new_frag)

# 2. В initializeGL добавляем glEnable(GL_BLEND)
old_init = """        glEnable(GL_DEPTH_TEST);"""
new_init = """        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);"""
content = content.replace(old_init, new_init)

# 3. В paintGL: рисуем прозрачные объекты после непрозрачных с glDepthMask(GL_FALSE)
# Находим место где рисуется сфера и добавляем логику
# Но проще: просто добавим glDepthMask(GL_FALSE) перед рисованием прозрачных объектов

# Для кубов
old_cube1 = """        // Рисуем куб 1
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), m_cubeMirror ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), m_cubeTransparent ? 1 : 0);"""
new_cube1 = """        // Рисуем куб 1
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), m_cubeMirror ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), m_cubeTransparent ? 1 : 0);
        if (m_cubeTransparent) glDepthMask(GL_FALSE);"""
content = content.replace(old_cube1, new_cube1)

# После куба 1 возвращаем glDepthMask
old_cube2 = """        // Рисуем куб 2
        model.setToIdentity();"""
new_cube2 = """        if (m_cubeTransparent) glDepthMask(GL_TRUE);
        // Рисуем куб 2
        model.setToIdentity();"""
content = content.replace(old_cube2, new_cube2)

# Для куба 2
old_cube2_draw = """        glUniformMatrix4fv(glGetUniformLocation(m_program, "model"), 1, GL_FALSE, model.constData());
        glDrawArrays(GL_TRIANGLES, 0, m_cubeVertexCount);
        
        // Рисуем сферу"""
new_cube2_draw = """        glUniformMatrix4fv(glGetUniformLocation(m_program, "model"), 1, GL_FALSE, model.constData());
        if (m_cubeTransparent) glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES, 0, m_cubeVertexCount);
        if (m_cubeTransparent) glDepthMask(GL_TRUE);
        
        // Рисуем сферу"""
content = content.replace(old_cube2_draw, new_cube2_draw)

# Для сферы
old_sphere = """        // Рисуем сферу
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), m_sphereMirror ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), m_sphereTransparent ? 1 : 0);"""
new_sphere = """        // Рисуем сферу
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), m_sphereMirror ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), m_sphereTransparent ? 1 : 0);
        if (m_sphereTransparent) glDepthMask(GL_FALSE);"""
content = content.replace(old_sphere, new_sphere)

# После сферы
old_sphere_end = """        glDrawArrays(GL_TRIANGLES, 0, m_sphereVertexCount);
        
        glDisableVertexAttribArray(0);"""
new_sphere_end = """        glDrawArrays(GL_TRIANGLES, 0, m_sphereVertexCount);
        if (m_sphereTransparent) glDepthMask(GL_TRUE);
        
        glDisableVertexAttribArray(0);"""
content = content.replace(old_sphere_end, new_sphere_end)

with open(os.path.join(base, "main.cpp"), "w", encoding="utf-8") as f:
    f.write(content)

print("[OK] main.cpp updated with mirror/transparency logic")
