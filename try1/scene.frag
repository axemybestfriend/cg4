#version 330 core
struct Material {
sampler2D diffuse;
vec3 specular;
float shininess;
};
struct DirLight { vec3 direction; vec3 ambient; vec3 diffuse; vec3 specular; };


in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
out vec4 FragColor;


uniform vec3 viewPos;
uniform Material material;
uniform DirLight light;


vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir){
	vec3 lightDir = normalize(-light.direction);
	float diff = max(dot(normal, lightDir), 0.0);
	vec3 reflectDir = reflect(-lightDir, normal);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
	vec3 ambient = light.ambient * vec3(texture(material.diffuse, TexCoords));
	vec3 diffuse = light.diffuse * diff * vec3(texture(material.diffuse, TexCoords));
	vec3 specular = light.specular * spec * material.specular;
	return ambient + diffuse + specular;
}

void main(){
	vec3 norm = normalize(Normal);
	vec3 viewDir = normalize(viewPos - FragPos);
	vec3 result = CalcDirLight(light, norm, viewDir);
	FragColor = vec4(result, 1.0);
}