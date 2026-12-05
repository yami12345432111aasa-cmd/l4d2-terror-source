<!-- dmx encoding keyvalues2 1 format schema 1 -->
"DmElement"
{					 	      
	"name" "string" "untitled"
	"typedefs" "element_array"
	[				  
		"DmElement"
		{
			"name" "string" "ResourceId_t"
			"typedefType" "string" "uint32"
		}		   
	]	     
	"enums" "element_array"
	[ 
		"DmElement"
		{
			"name" "string" "ResourceDictionaryVersion_t"
			"enumValues" "element_array" 
			[
				"DmElement"
				{
					"name" "string" "RESOURCE_DICT_VERSION"
					"value" "string" "1"
				}
			]
		},
		"DmElement"
		{
			"name" "string" "ResourceCompressionType_t"
			"enumValues" "element_array" 
			[
				"DmElement"
				{
					"name" "string" "RESOURCE_COMPRESSION_NONE"
					"value" "string" "0"
				}
			]
		},
		"DmElement"
		{
			"name" "string" "ResourceType_t"
			"enumValues" "element_array" 
			[
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_NONE"
					"value" "string" "0"
				},
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_STRING"
					"value" "string" "1"
				},
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_TEXTURE"
					"value" "string" "2"
				},
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_MATERIAL"
					"value" "string" "3"
				},
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_SHADER"
					"value" "string" "4"
				},
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_STATIC_PROP"
					"value" "string" "5"
				},
				"DmElement"
				{
					"name" "string" "RESOURCE_TYPE_WORLD"
					"value" "string" "6"
				}
			]
		}
	]
	"structs" "element_array" 
	[
		"DmElement"
		{
			"name" "string" "ResourceDictionary_t"
			"fields" "element_array" 
			[
				"DmElement"
				{
					"name" "string" "version"
					"fieldType" "string" "uint16"
				},
				"DmElement"
				{
					"name" "string" "compressionType"
					"fieldType" "string" "uint16"
				},
				"DmElement"
				{
					"name" "string" "uncompressedLength"
					"fieldType" "string" "uint32"
				},
				"DmElement"
				{
					"name" "string" "pageSize"
					"fieldType" "string" "uint32"
				}
			]
		},
		"DmElement"
		{
			"name" "string" "ResourceDictionaryGroup_t"
			"fields" "element_array" 
			[
				"DmElement"
				{
					"name" "string" "resourceType"
					"fieldType" "string" "uint32"
				},
				"DmElement"
				{
					"name" "string" "compressionType"
					"fieldType" "string" "uint16"
				},
				"DmElement"
				{
					"name" "string" "flags"
					"fieldType" "string" "uint16"
				},
				"DmElement"
				{
					"name" "string" "resource"
					"fieldType" "string" "ResourceDescription_t*"
				}
			]
		},
		"DmElement"
		{
			"name" "string" "ResourceDescription_t"
			"fields" "element_array" 
			[
				"DmElement"
				{
					"name" "string" "id"
					"fieldType" "string" "uint32"
				},
				"DmElement"
				{
					"name" "string" "data"
					"fieldType" "string" "void*"
				},
				"DmElement"
				{
					"name" "string" "size"
					"fieldType" "string" "uint32"
				},
				"DmElement"
				{
					"name" "string" "uncompressedSize"
					"fieldType" "string" "uint32"
				}
			]
		}						
	]
}

