#version 330

float ka = 0.5; // uniform
float kd = 0.8; // uniform
float ks = 5; // uniform
float sh = 30; // uniform

vec4 light_color = vec4(0,1,1,1); // uniform
vec4 object_color = vec4(1,1,1,1); // uniform

in vec3 v;
in vec3 n;
in vec3 l;
in vec3 h;

void main()
{
	vec4 I = ka * light_color +
	kd * max(dot(l,n),0) * light_color +
	ks * max(pow(dot(h,n),sh),0) * object_color;

	gl_FragColor = object_color * I;
}