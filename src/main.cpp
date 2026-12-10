#include <iostream>
#include <span>
#include <vector>

#define GLFW_INCLUDE_NONE

#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glm/glm.hpp>

#include "imgui.h"

#include <cgtub/camera_controller_turntable.hpp>
#include <cgtub/camera_perspective.hpp>
#include <cgtub/canvas.hpp>
#include <cgtub/event_dispatcher.hpp>
#include <cgtub/geometry.hpp>
#include <cgtub/gl_wrap.hpp>
#include <cgtub/image.hpp>
#include <cgtub/image_renderer.hpp>
#include <cgtub/primitives.hpp>

#include "helper.hpp"

// cmake --build build --parallel && ./build/Debug/ex3
int sign(int x);
void rasterize_line_flat(int x0, int y0, int x1, int y1, float z0, float z1, int width, int height, glm::vec3 color, bool show_depth_buffer, bool use_depth_buffer, std::vector<glm::vec3>* image, std::vector<float>* zBuffer);
void rasterize_line_steep(int x0, int y0, int x1, int y1, float z0, float z1, int width, int height, glm::vec3 color, bool show_depth_buffer, bool use_depth_buffer, std::vector<glm::vec3>* image, std::vector<float>* zBuffer);
void rasterize_mesh(std::vector<glm::vec4> positions, std::vector<glm::u32vec3> indices, std::vector<float>* zBuffer, glm::vec3 color, bool use_random_triangle_colors, bool use_z_buffer, bool show_z_buffer, bool cull_behind_camera, bool cull_front_faces, int width, int height, std::vector<glm::vec3>* image);
void rasterize_lines(std::vector<glm::vec4> points, std::vector<float>* zBuffer, std::vector<glm::vec3> colors, bool use_z_buffer, bool show_z_buffer, int const width, int const height, std::vector<glm::vec3>* image);

int main(int argc, char** argv)
{ 
    // Create a GLFW window and an OpenGL context
    // The event dispatcher records incoming events for a window
    // (e.g. change of size or mouse cursor movement)
    GLFWwindow*             window     = nullptr;
    cgtub::EventDispatcher* dispatcher = nullptr;
    if (!cgtub::init(640, 480, "CG1", &window, &dispatcher))
    {
        std::cerr << "Failed to initialize OpenGL window" << std::endl;
        return EXIT_FAILURE;
    }

    // A canvas is a (logical) subregion of a window, defined by a (normalized) extent.
    cgtub::Canvas canvas(window, cgtub::Extent{.x = 0.f, .y = 0.f, .width = 1.f, .height = 1.f});

    // There is no more "SimpleRenderer" that manages the camera
    // but now the camera is explicitly accessible in the code.
    // The `camera` instance is only data representing a perspective camera ...
    cgtub::PerspectiveCamera camera(/*fov_y=*/45.f, /*aspect=*/1, /*z_near=*/1.f, /*z_far=*/4.5f);

    // ... while the `camera_controller` controls the camera. 
    // This means, it processes user events and modifies
    // the camera parameters (i.e., rotating the camera if the user drags the mouse).
    cgtub::TurntableCameraController camera_controller(canvas, camera);


    // The rendering interface for this exercise is the `ImageRenderer`,
    // which can only render a canvas-filling image ...
    cgtub::ImageRenderer renderer(canvas);

    // ... so, in each frame, we want to generate image data
    // (i.e., a color for each pixel), which is then passed to the renderer.
    // The generated image should match the canvas aspect ratio,
    // so it's size (width, height) should be a multiple of the canvas'.
    cgtub::Rect viewport = canvas.viewport(true);
    int         width    = viewport.width;
    int         height   = viewport.height;

    // For large screen resolutions, the canvas resolution can be very
    // high and low-performance hardware may struggle to generate
    // the image data interactively. We therefore introduce the 
    // `subsampling_rate` that reduces the number of pixels to generate.
    // If the `subsampling_rate` is 1, then `image` has as many pixels
    // as the canvas. If it is n, every pixel in `image` corresponds to
    // n^2 pixels on the canvas.
    int subsampling_rate = 4;
    width  /= subsampling_rate;
    height /= subsampling_rate;

    // The image data itself (i.e. color for each pixel) is simply an array of colors. 
    // For a pixel (x,y) the color is accessed as image[y*width + x].
    std::vector<glm::vec3> image(width * height, glm::vec3(0));
    
    // Create the scene geometry (a coordinate system, a box and a sphere)...
    glm::vec3 axes_start_end[] = {
        glm::vec3(0, 0, 0), glm::vec3(1, 0, 0),
        glm::vec3(0, 0, 0), glm::vec3(0, 1, 0),
        glm::vec3(0, 0, 0), glm::vec3(0, 0, 1),
    };
    glm::vec3 axes_colors[] = {
        glm::vec3(1, 0, 0),
        glm::vec3(0, 1, 0),
        glm::vec3(0, 0, 1),
    };

    std::vector<glm::vec3> axes_colors_vec;
    axes_colors_vec.push_back(glm::vec3(1, 0, 0));
    axes_colors_vec.push_back(glm::vec3(0, 1, 0));
    axes_colors_vec.push_back(glm::vec3(0, 0, 1));

    std::vector<glm::vec3>    box_vertices;
    std::vector<glm::u32vec3> box_indices;
    cgtub::create_box_geometry(0.5f, &box_vertices, &box_indices);
    glm::vec3 box_color(1.f);

    std::vector<glm::vec3>    sphere_vertices;
    std::vector<glm::u32vec3> sphere_indices;
    cgtub::create_sphere_geometry(0.5f, &sphere_vertices, &sphere_indices);
    for (glm::vec3& v : sphere_vertices)
        v = v + glm::vec3(1, 0, 0);
    glm::vec3 sphere_color(0.f, 1.f, 0.f);

    // ...and reserve arrays for their NDC coordinates
    std::vector<glm::vec4> axes_start_end_ndc(std::size(axes_start_end));
    std::vector<glm::vec4> box_vertices_ndc(box_vertices.size());
    std::vector<glm::vec4> sphere_vertices_ndc(sphere_vertices.size());

    // Application state
    bool use_random_triangle_colors = false;
    bool use_z_buffer               = true;
    bool show_z_buffer              = false;
    bool cull_behind_camera         = false;
    bool cull_front_faces           = false;

    // ! buffer creation
    std::vector<float> zbuffer(width * height, 1000);


    // Main loop: one iteration is one frame
    float time = static_cast<float>(glfwGetTime());
    while (!glfwWindowShouldClose(window))
    {
        cgtub::begin_frame(window);

        // Track current time and elapsed time between frames (dt)
        float now = static_cast<float>(glfwGetTime());
        float dt  = now - time;
        time      = now;

        // Poll and record window events (resizing, key inputs, etc.)
        // The dispatcher is implicitly connected to the window and receives these events.
        dispatcher->poll_window_events();

        // The canvas and renderer must react to incoming events (resizing, user inputs, ...)
        canvas.update(dt, dispatcher);
        camera_controller.update(dt, dispatcher);

        ex3::GuiChanges gui_changes = ex3::gui(&subsampling_rate, &use_random_triangle_colors, &use_z_buffer, &show_z_buffer, &cull_behind_camera, &cull_front_faces);

        if (ex3::has_gui_changed_parameter(gui_changes, 0) || dispatcher->was_framebuffer_resized())
        {
            // If the window has been resized or subsampling was changed,
            // the image size needs to be adapted (unless it's zero)
            cgtub::Rect viewport = canvas.viewport(true);
            if (viewport.width != 0 && viewport.height != 0)
            {
                width  = viewport.width / subsampling_rate;
                height = viewport.height / subsampling_rate;
                image.resize(width * height);

                // ! resizing zBuffer with window size
                zbuffer.resize(width * height);
                
            }
        }

        // Transform the coordinate axes, the box and the sphere to NDC
        glm::mat4 view_projection_matrix = camera.projection() * camera.view();
        for (size_t i = 0; i < std::size(axes_start_end); ++i)
            axes_start_end_ndc[i] = view_projection_matrix * glm::vec4(axes_start_end[i], 1.f);
        for (size_t i = 0; i < box_vertices.size(); ++i)
            box_vertices_ndc[i] = view_projection_matrix * glm::vec4(box_vertices[i], 1.f);
        for (size_t i = 0; i < sphere_vertices.size(); ++i)
            sphere_vertices_ndc[i] = view_projection_matrix * glm::vec4(sphere_vertices[i], 1.f);

        // Fill the image with a dummy color (here, one could clear the image with a constant color)
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                // Display the generated image on the canvas 
                //image[y * width + x] = ex3::generate_dummy_color(x, y, width, height);
                image[y * width + x] = glm::vec3(0.1f,0.3f,0.1f);
                zbuffer[y * width + x] = 1000;
            }
        }

        //ndc is vec4 : std::vector<glm::vec4> axes_start_end_ndc : 6 entries, 3 pairs
        //image : std::vector<glm::vec3> image(width * height, glm::vec3(0));

        rasterize_lines(axes_start_end_ndc, &zbuffer, axes_colors_vec, use_z_buffer, show_z_buffer, width,height, &image);

        rasterize_mesh(box_vertices_ndc, box_indices, &zbuffer, glm::vec3(1,0,0), use_random_triangle_colors, use_z_buffer, show_z_buffer, cull_behind_camera, cull_front_faces, width, height, &image);

        rasterize_mesh(sphere_vertices_ndc, sphere_indices, &zbuffer, glm::vec3(0.5,0.7,0.1), use_random_triangle_colors, use_z_buffer, show_z_buffer, cull_behind_camera, cull_front_faces, width, height, &image);

        // (don't need to clear the canvas because image fully fills it)
        renderer.render(image, width, height);

        cgtub::end_frame(window);
    }

    cgtub::uninit(window, dispatcher);

    return EXIT_SUCCESS;
}


void rasterize_mesh(std::vector<glm::vec4> positions, std::vector<glm::u32vec3> indices, std::vector<float>* zBuffer, glm::vec3 color, bool use_random_triangle_colors, bool use_z_buffer, bool show_z_buffer, bool cull_behind_camera, bool cull_front_faces, int width, int height, std::vector<glm::vec3>* image) {

    //&use_random_triangle_colors, &use_z_buffer, &show_z_buffer, &cull_behind_camera, &cull_front_faces
    //jeder Eintrag indices[i] liegert 3 indices zu Positionen glm::vec4[] (noch nicht /w)
    //stellen Dreieck mit p1, p2, p3 dar

    //finde min,max width und min,max height von p1-p3 für bounding box

    //gehe durch alle Pixel in bounding box
    //berechnen von u, v in barycentric coordinates für jeden Pixel
    //gucken ob u,v,w in [0,1] liegen -> falls ja, färbe Pixel ein

    glm::mat4 ndcToSquare(1,0,0,0, 0,1,0,0, 0,0,1,0, 1,1,0,1);
    glm::mat4 squareToSceen(width/2,0,0,0, 0,height/2,0,0, 0,0,1,0, 0,0,0,1);

    for(glm::vec4 &v : positions) {
        v = squareToSceen * ndcToSquare * v;
    }

    for(glm::vec4 &v : positions) {
       v = v/v.w;
    }

    int i = 0;
    for(glm::u32vec3 triangle_indices : indices) {
        i ++;

        glm::vec3 p1 = positions[triangle_indices[0]];
        glm::vec3 p2 = positions[triangle_indices[1]];
        glm::vec3 p3 = positions[triangle_indices[2]];

        glm::vec3 color_final = use_random_triangle_colors ? ex3::get_random_color(i) : color;
        


        int x_min = std::floor(std::min(std::min(p1.x,p2.x), std::min(p2.x,p3.x)));
        int x_max = std::ceil(std::max(std::max(p1.x,p2.x), std::max(p2.x,p3.x)));

        int y_min = std::floor(std::min(std::min(p1.y,p2.y), std::min(p2.y,p3.y)));
        int y_max = std::ceil(std::max(std::max(p1.y,p2.y), std::max(p2.y,p3.y)));

        // check if triangle (partially) behind camera
        float z_min = std::min(std::min(p1.z,p2.z), std::min(p2.z,p3.z));
        if(z_min < -1 && cull_behind_camera) { //skip entire triangle
            continue;
        }


       
        // cull front faces (check if angle to normal-vector is < 90)
        if(cull_front_faces) {
            glm::vec3 cross_tmp = glm::cross(p2-p1,p3-p1);
            glm::vec3 normal = (cross_tmp)/(glm::length(cross_tmp));
            glm::vec3 camera(0,0,-1);

            float angle = std::acos((glm::dot(normal,camera))/(glm::length(normal) * glm::length(camera)));
            if(angle > 3.141/2) {continue;}
        }


        //clamp to screen size:
        x_min = std::max(x_min,0);
        y_min = std::max(y_min,0);

        x_max = std::min(x_max,width-1);
        y_max = std::min(y_max,height-1);

        for(int y_curent = y_min; y_curent <= y_max; y_curent++) { //jeden Pixel in bounding-box durchgehen (x_curent, y_curent)
            for(int x_curent = x_min; x_curent <= x_max; x_curent++) {

                float tmp_bottom = (p1.x - p3.x)*(p2.y - p3.y) - (p2.x - p3.x)*(p1.y - p3.y);

                float u = ((x_curent-p3.x)*(p2.y-p3.y) - (p2.x-p3.x)*(y_curent-p3.y))/tmp_bottom;
                
                float v = ((p1.x-p3.x)*(y_curent-p3.y) - (x_curent-p3.x)*(p1.y-p3.y))/tmp_bottom;

                float w = 1 - u - v;

                if(u > 1 || v > 1 || w > 1) {continue;} //skip pixel if not in triangle bounds
                if(u < 0 || v < 0 || w < 0) {continue;}

                //we have valid z for each p, but not for pixel, so need to interpolate (based on u,v,w)
                float depth_curent = u*p1.z + v*p2.z + w*p3.z;

                if(depth_curent < -1 || depth_curent > 1) { // outside far-near-bounds
                    continue;
                }
                    

                if(!use_z_buffer) {
                    (*image)[y_curent * width + x_curent] = color_final;
                    continue;
                }

                // TODO : when not using depth buffer, not created, so not shown


                //get prev zbuffer value:
                float depth_prev = (*zBuffer)[y_curent * width + x_curent];

                // TODO : background never gets rendered / stays empty color as image never overwritten as not color over max distance given

                if(depth_curent > depth_prev) { // problem with this
                    continue;
                }

                (*zBuffer)[y_curent * width + x_curent] = depth_curent;

                if(show_z_buffer) {
                    float depth_norm = ((*zBuffer)[y_curent * width + x_curent]+1)/2;
                    (*image)[y_curent * width + x_curent] = glm::vec3(depth_norm);
                    continue;
                }

                (*image)[y_curent * width + x_curent] = color_final;
            }
        }
    }
}


void rasterize_lines(std::vector<glm::vec4> points, std::vector<float>* zBuffer, std::vector<glm::vec3> colors, bool use_z_buffer, bool show_z_buffer, int const width, int const height, std::vector<glm::vec3>* image) {


    // TODO : fix clipping, depth buffer, show depth-buffer, culling behind?
    // z buffer wird schon übergeben

    // z buffer einfügen


    // * transform NDC-coordinates to screen space
    glm::mat4 ndcToSquare(1,0,0,0, 0,1,0,0, 0,0,1,0, 1,1,0,1);
    glm::mat4 squareToSceen(width/2,0,0,0, 0,height/2,0,0, 0,0,1,0, 0,0,0,1);
    for(glm::vec4 &v : points) {
        v = squareToSceen * ndcToSquare * v;
    }
    for(glm::vec4 &v : points) {
       v = v/v.w;
    }
    
    // * -- draw each line (2 points used in each iteration)
    for(int i = 0; i <= 2; i++) {

        glm::vec3 color_curent = colors[i];

        glm::vec3 start = points[i*2];
        glm::vec3 end = points[i*2+1];

        int start_x = std::round(start.x);
        int start_y = std::round(start.y);

        int end_x = std::round(end.x);
        int end_y = std::round(end.y);

        if(std::abs(end_y-start_y) < std::abs(end_x-start_x)) {
            rasterize_line_flat(start_x, start_y, end_x, end_y, start.z, end.z, width, height, color_curent, show_z_buffer, use_z_buffer, image, zBuffer);
        } else {
            rasterize_line_steep(start_x, start_y, end_x, end_y, start.z, end.z, width, height, color_curent, show_z_buffer, use_z_buffer, image, zBuffer);
        }
    }
}

void rasterize_line_flat(int x0, int y0, int x1, int y1, float z0, float z1, int width, int height, glm::vec3 color, bool show_depth_buffer, bool use_depth_buffer, std::vector<glm::vec3>* image, std::vector<float>* zBuffer) {


    //for each pixel, we already have depth, check depth in buffer
    // lower depth = render new, higher depth -> skip pixel


    float dx = x1 - x0;
    float dy = y1 - y0;
    
    int x = x0;
    int y = y0;

    float e = 2 * std::abs(dy) - std::abs(dx);

    while(1) {
        if(x >= width || y >= height || x < 0 || y < 0) {
            break;
        }
        if(x == x1 && y == y1) {
            break;
        }

        float t = std::sqrt((x - x0)*(x - x0) + (y - y0)*(y - y0))/std::sqrt((x1 - x0)*(x1 - x0) + (y1 - y0)*(y1 - y0));
        float depth_value = (1-t)*z0 + t*z1;

        if(depth_value > -1 && depth_value < 1) {
            float depth_prev = (*zBuffer)[y * width + x];

            if((depth_value < depth_prev) && use_depth_buffer) { // if new pixel to write
                
                (*zBuffer)[y * width + x] = depth_value;

                if(show_depth_buffer) {
                    float depth_norm = ((*zBuffer)[y * width + x]+1)/2;
                    (*image)[y * width + x] = glm::vec3(depth_norm);
                } else {
                    (*image)[y * width + x] = color;
                }

            } else if (depth_value < depth_prev) {

                (*zBuffer)[y * width + x] = depth_value;
                (*image)[y * width + x] = color;

            }
        }

        if(e <= 0) {
            x = x + sign(dx);
            e = e + 2 * std::abs(dy);
        } else {
            x = x + sign(dx);
            y = y + sign(dy);
            e = e + 2 * std::abs(dy) - 2 * std::abs(dx);
        }
    }   
}

void rasterize_line_steep(int x0, int y0, int x1, int y1, float z0, float z1, int width, int height, glm::vec3 color, bool show_depth_buffer, bool use_depth_buffer, std::vector<glm::vec3>* image, std::vector<float>* zBuffer) {

    float dx = x1 - x0;
    float dy = y1 - y0;
    
    int x = x0;
    int y = y0;

    float e = 2 * std::abs(dx) - std::abs(dy);

    while(1) {
        if(x >= width || y >= height || x < 0 || y < 0) {
            break;
        }
        if(x == x1 && y == y1) {
            break;
        }

        float t = std::sqrt((x - x0)*(x - x0) + (y - y0)*(y - y0))/std::sqrt((x1 - x0)*(x1 - x0) + (y1 - y0)*(y1 - y0));
        float depth_value = (1-t)*z0 + t*z1;

        if(depth_value > -1 && depth_value < 1) {
            float depth_prev = (*zBuffer)[y * width + x];

            if((depth_value < depth_prev) && use_depth_buffer) { // if new pixel to write
                
                (*zBuffer)[y * width + x] = depth_value;

                if(show_depth_buffer) {
                    float depth_norm = ((*zBuffer)[y * width + x]+1)/2;
                    (*image)[y * width + x] = glm::vec3(depth_norm);
                } else {
                    (*image)[y * width + x] = color;
                }

            } else if (depth_value < depth_prev) {

                (*zBuffer)[y * width + x] = depth_value;
                (*image)[y * width + x] = color;

            }
        }

        if(e <= 0) {
            y = y + sign(dy);
            e = e + 2 * std::abs(dx);
        } else {
            y = y + sign(dy);
            x = x + sign(dx);
            e = e + 2 * std::abs(dx) - 2 * std::abs(dy);
        }
    }   
}

int sign(int x) {
    if (x <= 0) {
        return -1;
    }
    return 1;
} 