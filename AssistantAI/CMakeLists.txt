add_library(AssistantAI SHARED)

target_sources(AssistantAI
	PUBLIC FILE_SET CXX_MODULES FILES
		AssistantAI.cppm
)
