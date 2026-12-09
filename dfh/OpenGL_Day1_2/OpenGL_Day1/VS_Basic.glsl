#version 330

layout (location = 0) in vec4 vertex_position;
layout (location = 1) in vec4 vertex_color;

uniform float theta;

uniform mat4 model_mat;
uniform mat4 view_mat;
uniform mat4 proj_mat;

out vec4 frag_color;
void main()
{
	//float x = vertex_position.x * cos(theta) + vertex_position.z * sin(theta);
	//float y = -vertex_position.x * sin(theta) + vertex_position.y * cos(theta);
	//float z = -vertex_position.x * sin(theta) + vertex_position.z * cos(theta);

	//gl_Position = vec4(x,vertex_position.y,z,1);

	gl_Position = proj_mat * view_mat * model_mat * vertex_position;
	
	frag_color = vertex_color;
}