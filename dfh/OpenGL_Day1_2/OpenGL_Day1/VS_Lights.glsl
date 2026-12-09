#version 330

layout (location = 0) in vec4 vertex_position;
layout (location = 1) in vec4 vertex_normal;

uniform mat4 model_mat;
uniform mat4 view_mat;
uniform mat4 proj_mat;

float ka = 0.5; // uniform
float kd = 0.8; // uniform
float ks = 5; // uniform
float sh = 30; // uniform

vec3 light_direction = vec3(1,1,1); // uniform
vec3 camera_position = vec3(0,0,3); // uniform

vec4 light_color = vec4(0,1,1,1); // uniform
vec4 object_color = vec4(1,1,1,1); // uniform

vec3 v;
vec3 n;
vec3 l;
vec3 h;

out vec4 frag_color;
void main()
{
	gl_Position = proj_mat * view_mat * model_mat * vertex_position;

	l = normalize(light_direction);
	n = normalize((normalize(model_mat * vertex_normal)).xyz);
	v = normalize(camera_position - (model_mat * vertex_position).xyz);
	h = normalize(v+l);
	
	vec4 I = ka * light_color +
	kd * max(dot(l,n),0) * light_color +
	ks * max(pow(dot(h,n),sh),0) * object_color;

	frag_color = object_color * I;
}