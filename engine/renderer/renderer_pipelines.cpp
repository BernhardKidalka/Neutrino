//------------------------------------------------------------------------------------------------------
// Copyright (c) 2025 Holochip Corporation
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
//------------------------------------------------------------------------------------------------------
//
// Project       : Neutrino Engine
// File          : Neutrino\engine\renderer\renderer_pipelines.cpp
// Modifications : B. Kidalka
// Date          : 2026-12-26
// Language      : C++
// Description   : Renderer pipelines implementation.
//
//------------------------------------------------------------------------------------------------------

#include "renderer.h"
#include "../core/logger.h"
#include "../components/mesh_component.h"

#include <string>


namespace Neutrino
{
    bool Renderer::createDescriptorSetLayout() 
    {
        try 
        {
            // create binding for a uniform buffer ...
            vk::DescriptorSetLayoutBinding uboLayoutBinding
            {
                .binding = static_cast<uint32_t>(0),
                .descriptorType = vk::DescriptorType::eUniformBuffer,
                .descriptorCount = static_cast<uint32_t>(1),
                .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            };

            // create binding for texture sampler ...
            vk::DescriptorSetLayoutBinding samplerLayoutBinding
            {
                .binding = static_cast<uint32_t>(1),
                .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                .descriptorCount = static_cast<uint32_t>(1),
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            };

            // create descriptor set layout ...
            std::array<vk::DescriptorSetLayoutBinding, 2> bindings = { uboLayoutBinding, samplerLayoutBinding };

            // descriptor indexing: set per-binding flags for UPDATE_AFTER_BIND if enabled ...
            vk::DescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsInfo{};
            std::array<vk::DescriptorBindingFlags, 2> bindingFlags{};
            if (descriptorIndexingEnabled_) 
            {
                if (descriptorBindingUniformBufferUpdateAfterBindEnabled_) 
                {
                    bindingFlags[0] = vk::DescriptorBindingFlagBits::eUpdateAfterBind | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;
                }
                if (descriptorBindingSampledImageUpdateAfterBindEnabled_) 
                {
                    bindingFlags[1] = vk::DescriptorBindingFlagBits::eUpdateAfterBind | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;
                }
                bindingFlagsInfo.bindingCount = static_cast<uint32_t>(bindingFlags.size());
                bindingFlagsInfo.pBindingFlags = bindingFlags.data();
            }

            vk::DescriptorSetLayoutCreateInfo layoutInfo{};
            layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
            layoutInfo.pBindings = bindings.data();
            if (descriptorIndexingEnabled_) 
            {
                layoutInfo.flags |= vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;
                layoutInfo.pNext = &bindingFlagsInfo;
            }

            descriptorSetLayout_ = vk::raii::DescriptorSetLayout(device_, layoutInfo);
            return true;
        }
        catch (const std::exception& e) 
        {
            Logger::Error("Failed to create descriptor set layout: " + std::string(e.what()));
            return false;
        }
    }
    
    bool Renderer::createPBRDescriptorSetLayout() 
    {
        try 
        {
            // create descriptor set layout bindings for PBR shader ...
            std::array baseBindings = 
            {
                // binding 0: uniform buffer (UBO)
                vk::DescriptorSetLayoutBinding
                {
                    .binding = 0,
                    .descriptorType = vk::DescriptorType::eUniformBuffer,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                },
                // binding 1: base color map and sampler
                vk::DescriptorSetLayoutBinding
                {
                    .binding = 1,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                },
                // binding 2: metallic roughness map and sampler
                vk::DescriptorSetLayoutBinding
                {
                    .binding = 2,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                },
                // binding 3: normal map and sampler
                vk::DescriptorSetLayoutBinding
                {
                    .binding = 3,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                },
                // binding 4: occlusion map and sampler
                vk::DescriptorSetLayoutBinding
                {
                    .binding = 4,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                },
                // binding 5: emissive map and sampler
                vk::DescriptorSetLayoutBinding
                {
                    .binding = 5,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                }
            };

            std::vector<vk::DescriptorSetLayoutBinding> bindings(baseBindings.begin(), baseBindings.end());

            // Structured buffers and Ray-query related bindings.
            // Only add them if the features are actually supported on the device.
            // binding 6: lights SSBO
            bindings.push_back(vk::DescriptorSetLayoutBinding
            {
                .binding = 6,
                .descriptorType = vk::DescriptorType::eStorageBuffer,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            });
            // binding 7: tile headers
            bindings.push_back(vk::DescriptorSetLayoutBinding
            {
                .binding = 7,
                .descriptorType = vk::DescriptorType::eStorageBuffer,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            });
            // binding 8: tile indices
            bindings.push_back(vk::DescriptorSetLayoutBinding
            {
                .binding = 8,
                .descriptorType = vk::DescriptorType::eStorageBuffer,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            });
            // binding 9: fragment debug output buffer
            bindings.push_back(vk::DescriptorSetLayoutBinding
            {
                .binding = 9,
                .descriptorType = vk::DescriptorType::eStorageBuffer,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            });

            // binding 10 is always present (planar reflections)
            bindings.push_back(vk::DescriptorSetLayoutBinding
            {
                .binding = 10,
                .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .pImmutableSamplers = nullptr
            });

            if (accelerationStructureEnabled_) 
            {
                // binding 11: TLAS
                bindings.push_back(vk::DescriptorSetLayoutBinding
                {
                    .binding = 11,
                    .descriptorType = vk::DescriptorType::eAccelerationStructureKHR,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                });
                // binding 12: geometry info
                bindings.push_back(vk::DescriptorSetLayoutBinding
                {
                    .binding = 12,
                    .descriptorType = vk::DescriptorType::eStorageBuffer,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                });
                // binding 13: material data
                bindings.push_back(vk::DescriptorSetLayoutBinding
                {
                    .binding = 13,
                    .descriptorType = vk::DescriptorType::eStorageBuffer,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                    .pImmutableSamplers = nullptr
                });
            }

            // create a descriptor set layout ...
            // descriptor indexing: set per-binding flags for UPDATE_AFTER_BIND on UBO (0) and sampled images (1..5)
            vk::DescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsInfo{};
            std::vector<vk::DescriptorBindingFlags> bindingFlags(bindings.size(), vk::DescriptorBindingFlags{});
            if (descriptorIndexingEnabled_) 
            {
                for (size_t i = 0; i < bindings.size(); ++i) 
                {
                    if (bindings[i].descriptorType == vk::DescriptorType::eUniformBuffer && descriptorBindingUniformBufferUpdateAfterBindEnabled_) 
                    {
                        bindingFlags[i] = vk::DescriptorBindingFlagBits::eUpdateAfterBind | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;
                    }
                    else if (bindings[i].descriptorType == vk::DescriptorType::eCombinedImageSampler && descriptorBindingSampledImageUpdateAfterBindEnabled_) 
                    {
                        bindingFlags[i] = vk::DescriptorBindingFlagBits::eUpdateAfterBind | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;
                    }
                }
                bindingFlagsInfo.bindingCount = static_cast<uint32_t>(bindingFlags.size());
                bindingFlagsInfo.pBindingFlags = bindingFlags.data();
            }

            vk::DescriptorSetLayoutCreateInfo layoutInfo{};
            layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
            layoutInfo.pBindings = bindings.data();
            if (descriptorIndexingEnabled_) 
            {
                layoutInfo.flags |= vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;
                layoutInfo.pNext = &bindingFlagsInfo;
            }

            pbrDescriptorSetLayout_ = vk::raii::DescriptorSetLayout(device_, layoutInfo);

            // binding 7: transparent passes input
            // layout for set 1: just the scene color texture
            vk::DescriptorSetLayoutBinding sceneColorBinding
            {
              .binding = 0, .descriptorType = vk::DescriptorType::eCombinedImageSampler, .descriptorCount = 1, .stageFlags = vk::ShaderStageFlagBits::eFragment
            };
            vk::DescriptorSetLayoutCreateInfo transparentLayoutInfo{ .bindingCount = 1, .pBindings = &sceneColorBinding };
            if (descriptorIndexingEnabled_ && descriptorBindingSampledImageUpdateAfterBindEnabled_) 
            {
                // make this sampler binding update-after-bind safe as well (optional)
                vk::DescriptorSetLayoutBindingFlagsCreateInfo transBindingFlagsInfo{};
                vk::DescriptorBindingFlags transFlags = vk::DescriptorBindingFlagBits::eUpdateAfterBind | vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;
                transBindingFlagsInfo.bindingCount = 1;
                transBindingFlagsInfo.pBindingFlags = &transFlags;
                transparentLayoutInfo.flags |= vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;
                transparentLayoutInfo.pNext = &transBindingFlagsInfo;

                // create the layout while the pNext chain is still valid (avoid dangling pointer)
                transparentDescriptorSetLayout_ = vk::raii::DescriptorSetLayout(device_, transparentLayoutInfo);
            }
            else 
            {
                // create without extra binding flags
                transparentDescriptorSetLayout_ = vk::raii::DescriptorSetLayout(device_, transparentLayoutInfo);
            }

            return true;
        }
        catch (const std::exception& e) 
        {
            Logger::Error("Failed to create PBR descriptor set layout: " + std::string(e.what()));
            return false;
        }
    }

    // create graphics pipeline for rendering
    bool Renderer::createGraphicsPipeline()
    {
        try 
        {
            // read shader code (reverted to use the Slang-compiled texturedMesh shader)
            auto shaderCode = ReadFile("engine/shaders/texturedMesh.spv");

            // create shader module
            vk::raii::ShaderModule shaderModule = createShaderModule(shaderCode);

            // create shader stage info ...
            vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
            vertShaderStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
            vertShaderStageInfo.module = *shaderModule;
            vertShaderStageInfo.pName = "VSMain";

            vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
            fragShaderStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
            fragShaderStageInfo.module = *shaderModule;
            fragShaderStageInfo.pName = "PSMain";

            vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

            // create vertex input info with instancing support ...
            auto vertexBindingDescription = Vertex::getBindingDescription();
            auto instanceBindingDescription = InstanceData::getBindingDescription();
            std::array<vk::VertexInputBindingDescription, 2> bindingDescriptions = 
            {
                vertexBindingDescription,
                instanceBindingDescription
            };

            auto vertexAttributeDescriptions = Vertex::getAttributeDescriptions();
            auto instanceAttributeDescriptions = InstanceData::getAttributeDescriptions();

            // combine all attribute descriptions (no duplicates) ...
            std::vector<vk::VertexInputAttributeDescription> allAttributeDescriptions;
            allAttributeDescriptions.insert(allAttributeDescriptions.end(), vertexAttributeDescriptions.begin(), vertexAttributeDescriptions.end());
            allAttributeDescriptions.insert(allAttributeDescriptions.end(), instanceAttributeDescriptions.begin(), instanceAttributeDescriptions.end());

            // note: materialIndex attribute (location 11) is not used by current shaders

            vk::PipelineVertexInputStateCreateInfo vertexInputInfo
            {
                .vertexBindingDescriptionCount = static_cast<uint32_t>(bindingDescriptions.size()),
                .pVertexBindingDescriptions = bindingDescriptions.data(),
                .vertexAttributeDescriptionCount = static_cast<uint32_t>(allAttributeDescriptions.size()),
                .pVertexAttributeDescriptions = allAttributeDescriptions.data()
            };

            // create input assembly info ...
            vk::PipelineInputAssemblyStateCreateInfo inputAssembly
            {
                .topology = vk::PrimitiveTopology::eTriangleList,
                .primitiveRestartEnable = VK_FALSE
            };

            // create viewport state info ...
            vk::PipelineViewportStateCreateInfo viewportState
            {
                .viewportCount = 1,
                .scissorCount = 1
            };

            // create rasterization state info ...
            vk::PipelineRasterizationStateCreateInfo rasterizer
            {
                .depthClampEnable = VK_FALSE,
                .rasterizerDiscardEnable = VK_FALSE,
                .polygonMode = vk::PolygonMode::eFill,
                .cullMode = vk::CullModeFlagBits::eNone,
                .frontFace = vk::FrontFace::eCounterClockwise,
                .depthBiasEnable = VK_FALSE,
                .lineWidth = 1.0f
            };

            // create multisample state info ...
            vk::PipelineMultisampleStateCreateInfo multisampling
            {
                .rasterizationSamples = vk::SampleCountFlagBits::e1,
                .sampleShadingEnable = VK_FALSE
            };

            // create depth stencil state info ...
            vk::PipelineDepthStencilStateCreateInfo depthStencil
            {
                .depthTestEnable = VK_TRUE,
                .depthWriteEnable = VK_TRUE,
                // use LessOrEqual so that the main shading pass works after a depth pre-pass
                .depthCompareOp = vk::CompareOp::eLessOrEqual,
                .depthBoundsTestEnable = VK_FALSE,
                .stencilTestEnable = VK_FALSE
            };

            // create a color blend attachment state ...
            vk::PipelineColorBlendAttachmentState colorBlendAttachment
            {
                .blendEnable = VK_FALSE,
                .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
            };

            // create color blend state info ...
            vk::PipelineColorBlendStateCreateInfo colorBlending
            {
                .logicOpEnable = VK_FALSE,
                .logicOp = vk::LogicOp::eCopy,
                .attachmentCount = 1,
                .pAttachments = &colorBlendAttachment
            };

            // create dynamic state info ...
            std::vector dynamicStates = 
            {
                vk::DynamicState::eViewport,
                vk::DynamicState::eScissor
            };

            vk::PipelineDynamicStateCreateInfo dynamicState
            {
                .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
                .pDynamicStates = dynamicStates.data()
            };

            // create pipeline layout ...
            vk::PipelineLayoutCreateInfo pipelineLayoutInfo
            {
                .setLayoutCount = 1,
                .pSetLayouts = &*descriptorSetLayout_,
                .pushConstantRangeCount = 0,
                .pPushConstantRanges = nullptr
            };

            pipelineLayout_ = vk::raii::PipelineLayout(device_, pipelineLayoutInfo);

            // create pipeline rendering info ...
            vk::Format depthFormat = findDepthFormat();
            Logger::Info("Creating main graphics pipeline with depth format: " + std::to_string(static_cast<int>(depthFormat)));

            vk::PipelineRenderingCreateInfo pipelineRenderingInfo{};
            pipelineRenderingInfo.sType = vk::StructureType::ePipelineRenderingCreateInfo;
            pipelineRenderingInfo.colorAttachmentCount = 1;
            pipelineRenderingInfo.pColorAttachmentFormats = &swapChainImageFormat_;
            pipelineRenderingInfo.depthAttachmentFormat = depthFormat;
            pipelineRenderingInfo.stencilAttachmentFormat = vk::Format::eUndefined;

            // create the graphics pipeline ...
            vk::PipelineRasterizationStateCreateInfo rasterizerBack = rasterizer;
            
            // disable back-face culling for opaque PBR to avoid disappearing geometry when
            // instance/model transforms flip winding (ensures PASS 1 actually shades pixels)
            rasterizerBack.cullMode = vk::CullModeFlagBits::eNone;

            vk::GraphicsPipelineCreateInfo pipelineInfo{};
            pipelineInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            pipelineInfo.pNext = &pipelineRenderingInfo;
            pipelineInfo.stageCount = 2;
            pipelineInfo.pStages = shaderStages;
            pipelineInfo.pVertexInputState = &vertexInputInfo;
            pipelineInfo.pInputAssemblyState = &inputAssembly;
            pipelineInfo.pViewportState = &viewportState;
            pipelineInfo.pRasterizationState = &rasterizerBack;
            pipelineInfo.pMultisampleState = &multisampling;
            pipelineInfo.pDepthStencilState = &depthStencil;
            pipelineInfo.pColorBlendState = &colorBlending;
            pipelineInfo.pDynamicState = &dynamicState;
            pipelineInfo.layout = *pipelineLayout_;

            graphicsPipeline_ = vk::raii::Pipeline(device_, nullptr, pipelineInfo);
            
            return true;
        }
        catch (const std::exception& e) 
        {
            Logger::Error("Failed to create graphics pipeline: " + std::string(e.what()));
            return false;
        }
    }

    // create PBR pipeline for physically based rendering
    bool Renderer::createPBRPipeline() 
    {
        try 
        {
            // create PBR descriptor set layout
            if (!createPBRDescriptorSetLayout()) 
            {
                return false;
            }

            // read shader code ...
            std::string shaderPath = "engine/shaders/pbr.spv";
            if (!rayQueryEnabled_ || !accelerationStructureEnabled_) 
            {
                Logger::Info("Ray Query not supported/enabled. Using optimized Android PBR shader.");
                shaderPath = "engine/shaders/pbr_android.spv";
            }
            auto shaderCode = ReadFile(shaderPath);
            Logger::Info("PBR shader read successfully " + shaderPath + ", size: " + std::to_string(shaderCode.size()));

            // create shader module
            vk::raii::ShaderModule shaderModule = createShaderModule(shaderCode);
            Logger::Info("PBR shader module created");

            // create shader stage info ...
            Logger::Info("Creating shader stage info ...");
            vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
            vertShaderStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
            vertShaderStageInfo.module = *shaderModule;
            vertShaderStageInfo.pName = "VSMain";

            vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
            fragShaderStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
            fragShaderStageInfo.module = *shaderModule;
            fragShaderStageInfo.pName = "PSMain";

            // fragment entry point specialized for architectural glass
            vk::PipelineShaderStageCreateInfo fragGlassStageInfo{};
            fragGlassStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            fragGlassStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
            fragGlassStageInfo.module = *shaderModule;
            fragGlassStageInfo.pName = "GlassPSMain";
            Logger::Info("Shader stage info created");

            vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

            // define vertex and instance binding descriptions ...
            Logger::Info("Defining vertex input descriptions ...");
            auto vertexBindingDescription = Vertex::getBindingDescription();
            auto instanceBindingDescription = InstanceData::getBindingDescription();
            std::array<vk::VertexInputBindingDescription, 2> bindingDescriptions = 
            {
                vertexBindingDescription,
                instanceBindingDescription
            };

            // define vertex and instance attribute descriptions ...
            auto vertexAttributeDescriptions = Vertex::getAttributeDescriptions();
            auto instanceModelMatrixAttributes = InstanceData::getModelMatrixAttributeDescriptions();
            auto instanceNormalMatrixAttributes = InstanceData::getNormalMatrixAttributeDescriptions();

            // combine all attribute descriptions ...
            std::vector<vk::VertexInputAttributeDescription> allAttributeDescriptions;
            allAttributeDescriptions.insert(allAttributeDescriptions.end(), vertexAttributeDescriptions.begin(), vertexAttributeDescriptions.end());
            allAttributeDescriptions.insert(allAttributeDescriptions.end(), instanceModelMatrixAttributes.begin(), instanceModelMatrixAttributes.end());
            allAttributeDescriptions.insert(allAttributeDescriptions.end(), instanceNormalMatrixAttributes.begin(), instanceNormalMatrixAttributes.end());

            vk::PipelineVertexInputStateCreateInfo vertexInputInfo{};
            vertexInputInfo.sType = vk::StructureType::ePipelineVertexInputStateCreateInfo;
            vertexInputInfo.vertexBindingDescriptionCount = static_cast<uint32_t>(bindingDescriptions.size());
            vertexInputInfo.pVertexBindingDescriptions = bindingDescriptions.data();
            vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(allAttributeDescriptions.size());
            vertexInputInfo.pVertexAttributeDescriptions = allAttributeDescriptions.data();

            // create input assembly info ...
            vk::PipelineInputAssemblyStateCreateInfo inputAssembly{};
            inputAssembly.sType = vk::StructureType::ePipelineInputAssemblyStateCreateInfo;
            inputAssembly.topology = vk::PrimitiveTopology::eTriangleList;
            inputAssembly.primitiveRestartEnable = vk::False;

            // create viewport state info ...
            vk::PipelineViewportStateCreateInfo viewportState{};
            viewportState.sType = vk::StructureType::ePipelineViewportStateCreateInfo;
            viewportState.viewportCount = 1;
            viewportState.scissorCount = 1;

            // create rasterization state info ...
            vk::PipelineRasterizationStateCreateInfo rasterizer{};
            rasterizer.sType = vk::StructureType::ePipelineRasterizationStateCreateInfo;
            rasterizer.depthClampEnable = vk::False;
            rasterizer.rasterizerDiscardEnable = vk::False;
            rasterizer.polygonMode = vk::PolygonMode::eFill;
            rasterizer.cullMode = vk::CullModeFlagBits::eNone;
            rasterizer.frontFace = vk::FrontFace::eCounterClockwise;
            rasterizer.depthBiasEnable = vk::False;
            rasterizer.lineWidth = 1.0f;

            // create multisample state info ...
            vk::PipelineMultisampleStateCreateInfo multisampling{};
            multisampling.sType = vk::StructureType::ePipelineMultisampleStateCreateInfo;
            multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;
            multisampling.sampleShadingEnable = vk::False;

            // create depth stencil state info ...
            vk::PipelineDepthStencilStateCreateInfo depthStencil{};
            depthStencil.sType = vk::StructureType::ePipelineDepthStencilStateCreateInfo;
            depthStencil.depthTestEnable = vk::True;
            depthStencil.depthWriteEnable = vk::True;
            depthStencil.depthCompareOp = vk::CompareOp::eLess;
            depthStencil.depthBoundsTestEnable = vk::False;
            depthStencil.stencilTestEnable = vk::False;

            // create a color blend attachment state ...
            vk::PipelineColorBlendAttachmentState colorBlendAttachment{};
            colorBlendAttachment.blendEnable = vk::False;
            colorBlendAttachment.colorWriteMask = 
                vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;

            // create color blend state info ...
            vk::PipelineColorBlendStateCreateInfo colorBlending{};
            colorBlending.sType = vk::StructureType::ePipelineColorBlendStateCreateInfo;
            colorBlending.logicOpEnable = vk::False;
            colorBlending.logicOp = vk::LogicOp::eCopy;
            colorBlending.attachmentCount = 1;
            colorBlending.pAttachments = &colorBlendAttachment;

            // create dynamic state info ...
            std::vector dynamicStates = 
            {
                vk::DynamicState::eViewport,
                vk::DynamicState::eScissor
            };

            vk::PipelineDynamicStateCreateInfo dynamicState{};
            dynamicState.sType = vk::StructureType::ePipelineDynamicStateCreateInfo;
            dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
            dynamicState.pDynamicStates = dynamicStates.data();

            // create push constant range for material properties ...
            vk::PushConstantRange pushConstantRange{};
            pushConstantRange.stageFlags = vk::ShaderStageFlagBits::eFragment;
            pushConstantRange.offset = 0;
            pushConstantRange.size = sizeof(MaterialProperties);

            std::array<vk::DescriptorSetLayout, 2> transparentSetLayouts = { *pbrDescriptorSetLayout_, *transparentDescriptorSetLayout_ };
            // create a pipeline layout for opaque PBR with only the PBR descriptor set (set 0)
            std::array<vk::DescriptorSetLayout, 1> pbrOnlySetLayouts = { *pbrDescriptorSetLayout_ };
            // create BOTH pipeline layouts with two descriptor sets (PBR set 0 + scene color set 1)
            vk::PipelineLayoutCreateInfo pipelineLayoutInfo{};
            pipelineLayoutInfo.sType = vk::StructureType::ePipelineLayoutCreateInfo;
            pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(transparentSetLayouts.size());
            pipelineLayoutInfo.pSetLayouts = transparentSetLayouts.data();
            pipelineLayoutInfo.pushConstantRangeCount = 1;
            pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

            Logger::Info("Creating pipeline layout ...");
            pbrPipelineLayout_ = vk::raii::PipelineLayout(device_, pipelineLayoutInfo);
            Logger::Info("Pipeline layout created");

            // transparent PBR layout uses the same two-set layout ...
            vk::PipelineLayoutCreateInfo transparentPipelineLayoutInfo{};
            transparentPipelineLayoutInfo.sType = vk::StructureType::ePipelineLayoutCreateInfo;
            transparentPipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(transparentSetLayouts.size());
            transparentPipelineLayoutInfo.pSetLayouts = transparentSetLayouts.data();
            transparentPipelineLayoutInfo.pushConstantRangeCount = 1;
            transparentPipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;
            Logger::Info("Creating transparent pipeline layout ...");
            pbrTransparentPipelineLayout_ = vk::raii::PipelineLayout(device_, transparentPipelineLayoutInfo);
            Logger::Info("Transparent pipeline layout created");

            // create pipeline rendering info ...
            vk::Format depthFormat = findDepthFormat();
            Logger::Info("Creating opaque PBR pipeline ...");

            vk::PipelineRenderingCreateInfo pipelineRenderingInfo{};
            pipelineRenderingInfo.sType = vk::StructureType::ePipelineRenderingCreateInfo;
            pipelineRenderingInfo.colorAttachmentCount = 1;
            pipelineRenderingInfo.pColorAttachmentFormats = &swapChainImageFormat_;
            pipelineRenderingInfo.depthAttachmentFormat = depthFormat;
            pipelineRenderingInfo.stencilAttachmentFormat = vk::Format::eUndefined;

            // 1) opaque PBR pipeline (no blending, depth writes enabled) ...
            vk::PipelineColorBlendAttachmentState opaqueBlendAttachment = colorBlendAttachment;
            opaqueBlendAttachment.blendEnable = VK_FALSE;

            vk::PipelineColorBlendStateCreateInfo colorBlendingOpaque{};
            colorBlendingOpaque.sType = vk::StructureType::ePipelineColorBlendStateCreateInfo;
            colorBlendingOpaque.logicOpEnable = VK_FALSE;
            colorBlendingOpaque.logicOp = vk::LogicOp::eCopy;
            colorBlendingOpaque.attachmentCount = 1;
            colorBlendingOpaque.pAttachments = &opaqueBlendAttachment;

            vk::PipelineDepthStencilStateCreateInfo depthStencilOpaque = depthStencil;
            depthStencilOpaque.depthWriteEnable = VK_TRUE;

            vk::PipelineRasterizationStateCreateInfo rasterizerBack = rasterizer;
            rasterizerBack.cullMode = vk::CullModeFlagBits::eBack;

            // For architectural glass we often want to see both the inner and outer
            // walls of thin shells (e.g., bar glasses viewed from above). Use
            // no culling for the glass pipeline to render both sides, while
            // keeping back-face culling for the generic PBR pipelines.
            vk::PipelineRasterizationStateCreateInfo rasterizerGlass = rasterizer;
            rasterizerGlass.cullMode = vk::CullModeFlagBits::eNone;

            vk::GraphicsPipelineCreateInfo opaquePipelineInfo{};
            opaquePipelineInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            opaquePipelineInfo.pNext = &pipelineRenderingInfo;
            opaquePipelineInfo.stageCount = 2;
            opaquePipelineInfo.pStages = shaderStages;
            opaquePipelineInfo.pVertexInputState = &vertexInputInfo;
            opaquePipelineInfo.pInputAssemblyState = &inputAssembly;
            opaquePipelineInfo.pViewportState = &viewportState;
            opaquePipelineInfo.pRasterizationState = &rasterizerBack;
            opaquePipelineInfo.pMultisampleState = &multisampling;
            opaquePipelineInfo.pDepthStencilState = &depthStencilOpaque;
            opaquePipelineInfo.pColorBlendState = &colorBlendingOpaque;
            opaquePipelineInfo.pDynamicState = &dynamicState;
            opaquePipelineInfo.layout = *pbrPipelineLayout_;

            Logger::Info("Calling vkCreateGraphicsPipelines for opaque PBR ...");
            pbrGraphicsPipeline_ = vk::raii::Pipeline(device_, nullptr, opaquePipelineInfo);
            Logger::Info("Opaque PBR pipeline created");

            // 1b) opaque PBR pipeline variant for color pass after a depth pre-pass
            // depth writes disabled (read-only) and compare against pre-pass depth ...
            vk::PipelineDepthStencilStateCreateInfo depthStencilAfterPrepass = depthStencil;
            depthStencilAfterPrepass.depthTestEnable = VK_TRUE;
            depthStencilAfterPrepass.depthWriteEnable = VK_FALSE;
            depthStencilAfterPrepass.depthCompareOp = vk::CompareOp::eEqual;

            vk::GraphicsPipelineCreateInfo opaqueAfterPrepassInfo{};
            opaqueAfterPrepassInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            opaqueAfterPrepassInfo.pNext = &pipelineRenderingInfo;
            opaqueAfterPrepassInfo.stageCount = 2;
            opaqueAfterPrepassInfo.pStages = shaderStages;
            opaqueAfterPrepassInfo.pVertexInputState = &vertexInputInfo;
            opaqueAfterPrepassInfo.pInputAssemblyState = &inputAssembly;
            opaqueAfterPrepassInfo.pViewportState = &viewportState;
            opaqueAfterPrepassInfo.pRasterizationState = &rasterizerBack;
            opaqueAfterPrepassInfo.pMultisampleState = &multisampling;
            opaqueAfterPrepassInfo.pDepthStencilState = &depthStencilAfterPrepass;
            opaqueAfterPrepassInfo.pColorBlendState = &colorBlendingOpaque;
            opaqueAfterPrepassInfo.pDynamicState = &dynamicState;
            opaqueAfterPrepassInfo.layout = *pbrPipelineLayout_;

            pbrPrepassGraphicsPipeline_ = vk::raii::Pipeline(device_, nullptr, opaqueAfterPrepassInfo);

            // 1c) reflection PBR pipeline for mirrored off-screen pass (cull none to avoid winding issues) ...
            vk::PipelineRasterizationStateCreateInfo rasterizerReflection = rasterizer;
            rasterizerReflection.cullMode = vk::CullModeFlagBits::eNone;
            vk::GraphicsPipelineCreateInfo reflectionPipelineInfo{};
            reflectionPipelineInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            reflectionPipelineInfo.pNext = &pipelineRenderingInfo;
            reflectionPipelineInfo.stageCount = 2;
            reflectionPipelineInfo.pStages = shaderStages;
            reflectionPipelineInfo.pVertexInputState = &vertexInputInfo;
            reflectionPipelineInfo.pInputAssemblyState = &inputAssembly;
            reflectionPipelineInfo.pViewportState = &viewportState;
            reflectionPipelineInfo.pRasterizationState = &rasterizerReflection;
            reflectionPipelineInfo.pMultisampleState = &multisampling;
            reflectionPipelineInfo.pDepthStencilState = &depthStencilOpaque;
            reflectionPipelineInfo.pColorBlendState = &colorBlendingOpaque;
            reflectionPipelineInfo.pDynamicState = &dynamicState;
            reflectionPipelineInfo.layout = *pbrPipelineLayout_;

            pbrReflectionGraphicsPipeline_ = vk::raii::Pipeline(device_, nullptr, reflectionPipelineInfo);

            // 2) blended PBR pipeline (straight alpha blending, depth writes disabled for translucency) ...
            vk::PipelineColorBlendAttachmentState blendedAttachment = colorBlendAttachment;
            blendedAttachment.blendEnable = VK_TRUE;
            // straight alpha blending: out.rgb = src.rgb*src.a + dst.rgb*(1-src.a)
            blendedAttachment.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha;
            blendedAttachment.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha;
            // alpha channel keeps destination scaled by inverse src alpha
            blendedAttachment.srcAlphaBlendFactor = vk::BlendFactor::eOne;
            blendedAttachment.dstAlphaBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha;
            vk::PipelineColorBlendStateCreateInfo colorBlendingBlended{ .attachmentCount = 1, .pAttachments = &blendedAttachment };
            vk::PipelineDepthStencilStateCreateInfo depthStencilBlended = depthStencil;
            depthStencilBlended.depthWriteEnable = VK_FALSE;
            depthStencilBlended.depthCompareOp = vk::CompareOp::eLessOrEqual;

            vk::GraphicsPipelineCreateInfo blendedPipelineInfo{};
            blendedPipelineInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            blendedPipelineInfo.pNext = &pipelineRenderingInfo;
            blendedPipelineInfo.stageCount = 2;
            blendedPipelineInfo.pStages = shaderStages;
            blendedPipelineInfo.pVertexInputState = &vertexInputInfo;
            blendedPipelineInfo.pInputAssemblyState = &inputAssembly;
            blendedPipelineInfo.pViewportState = &viewportState;
            blendedPipelineInfo.pRasterizationState = &rasterizerBack;
            blendedPipelineInfo.pMultisampleState = &multisampling;
            blendedPipelineInfo.pDepthStencilState = &depthStencilBlended;
            blendedPipelineInfo.pColorBlendState = &colorBlendingBlended;
            blendedPipelineInfo.pDynamicState = &dynamicState;
            blendedPipelineInfo.layout = *pbrTransparentPipelineLayout_;

            pbrBlendGraphicsPipeline_ = vk::raii::Pipeline(device_, nullptr, blendedPipelineInfo);

            // 3) glass pipeline (architectural glass) - uses the same vertex input and
            // descriptor layouts, but a dedicated fragment shader entry point
            // (GlassPSMain) for more stable glass shading ...
            vk::PipelineShaderStageCreateInfo glassStages[] = { vertShaderStageInfo, fragGlassStageInfo };

            vk::GraphicsPipelineCreateInfo glassPipelineInfo{};
            glassPipelineInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            glassPipelineInfo.pNext = &pipelineRenderingInfo;
            glassPipelineInfo.stageCount = 2;
            glassPipelineInfo.pStages = glassStages;
            glassPipelineInfo.pVertexInputState = &vertexInputInfo;
            glassPipelineInfo.pInputAssemblyState = &inputAssembly;
            glassPipelineInfo.pViewportState = &viewportState;
            glassPipelineInfo.pRasterizationState = &rasterizerGlass;
            glassPipelineInfo.pMultisampleState = &multisampling;
            glassPipelineInfo.pDepthStencilState = &depthStencilBlended;
            glassPipelineInfo.pColorBlendState = &colorBlendingBlended;
            glassPipelineInfo.pDynamicState = &dynamicState;
            glassPipelineInfo.layout = *pbrTransparentPipelineLayout_;

            glassGraphicsPipeline_ = vk::raii::Pipeline(device_, nullptr, glassPipelineInfo);

            return true;
        }
        catch (const std::exception& e) 
        {
            Logger::Error("Failed to create PBR pipeline: " + std::string(e.what()));
            return false;
        }
    }
    
    // create lighting pipeline
    bool Renderer::createLightingPipeline() 
    {
        try 
        {
            // read shader code
            auto shaderCode = ReadFile("engine/shaders/lighting.spv");

            // create shader module
            vk::raii::ShaderModule shaderModule = createShaderModule(shaderCode);

            // create shader stage info ...
            vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
            vertShaderStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
            vertShaderStageInfo.module = *shaderModule;
            vertShaderStageInfo.pName = "VSMain";

            vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
            fragShaderStageInfo.sType = vk::StructureType::ePipelineShaderStageCreateInfo;
            fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
            fragShaderStageInfo.module = *shaderModule;
            fragShaderStageInfo.pName = "PSMain";

            vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

            // create vertex input info ...
            auto bindingDescription = Vertex::getBindingDescription();
            auto attributeDescriptions = Vertex::getAttributeDescriptions();

            vk::PipelineVertexInputStateCreateInfo vertexInputInfo
            {
                .vertexBindingDescriptionCount = 1,
                .pVertexBindingDescriptions = &bindingDescription,
                .vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
                .pVertexAttributeDescriptions = attributeDescriptions.data()
            };

            // create input assembly info ...
            vk::PipelineInputAssemblyStateCreateInfo inputAssembly
            {
                .topology = vk::PrimitiveTopology::eTriangleList,
                .primitiveRestartEnable = VK_FALSE
            };

            // create viewport state info ...
            vk::PipelineViewportStateCreateInfo viewportState
            {
                .viewportCount = 1,
                .scissorCount = 1
            };

            // create rasterization state info ...
            vk::PipelineRasterizationStateCreateInfo rasterizer
            {
                .depthClampEnable = VK_FALSE,
                .rasterizerDiscardEnable = VK_FALSE,
                .polygonMode = vk::PolygonMode::eFill,
                .cullMode = vk::CullModeFlagBits::eNone,
                .frontFace = vk::FrontFace::eCounterClockwise,
                .depthBiasEnable = VK_FALSE,
                .lineWidth = 1.0f
            };

            // create multisample state info ...
            vk::PipelineMultisampleStateCreateInfo multisampling
            {
                .rasterizationSamples = vk::SampleCountFlagBits::e1,
                .sampleShadingEnable = VK_FALSE
            };

            // create depth stencil state info ...
            vk::PipelineDepthStencilStateCreateInfo depthStencil
            {
                .depthTestEnable = VK_TRUE,
                .depthWriteEnable = VK_TRUE,
                .depthCompareOp = vk::CompareOp::eLess,
                .depthBoundsTestEnable = VK_FALSE,
                .stencilTestEnable = VK_FALSE
            };

            // create a color blend attachment state ...
            vk::PipelineColorBlendAttachmentState colorBlendAttachment
            {
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
                .dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
                .colorBlendOp = vk::BlendOp::eAdd,
                .srcAlphaBlendFactor = vk::BlendFactor::eOne,
                .dstAlphaBlendFactor = vk::BlendFactor::eZero,
                .alphaBlendOp = vk::BlendOp::eAdd,
                .colorWriteMask = 
                    vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
            };

            // create color blend state info ...
            vk::PipelineColorBlendStateCreateInfo colorBlending
            {
                .logicOpEnable = VK_FALSE,
                .logicOp = vk::LogicOp::eCopy,
                .attachmentCount = 1,
                .pAttachments = &colorBlendAttachment
            };

            // create dynamic state info ...
            std::vector dynamicStates = 
            {
                vk::DynamicState::eViewport,
                vk::DynamicState::eScissor
            };

            vk::PipelineDynamicStateCreateInfo dynamicState
            {
                .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
                .pDynamicStates = dynamicStates.data()
            };

            // create push constant range for material properties ...
            vk::PushConstantRange pushConstantRange
            {
                .stageFlags = vk::ShaderStageFlagBits::eFragment,
                .offset = 0,
                .size = sizeof(MaterialProperties)
            };

            // create pipeline layout ...
            vk::PipelineLayoutCreateInfo pipelineLayoutInfo
            {
                .setLayoutCount = 1,
                .pSetLayouts = &*descriptorSetLayout_,
                .pushConstantRangeCount = 1,
                .pPushConstantRanges = &pushConstantRange
            };

            lightingPipelineLayout_ = vk::raii::PipelineLayout(device_, pipelineLayoutInfo);

            // create pipeline rendering info ...
            vk::Format depthFormat = findDepthFormat();

            vk::PipelineRenderingCreateInfo pipelineRenderingInfo{};
            pipelineRenderingInfo.sType = vk::StructureType::ePipelineRenderingCreateInfo;
            pipelineRenderingInfo.colorAttachmentCount = 1;
            pipelineRenderingInfo.pColorAttachmentFormats = &swapChainImageFormat_;
            pipelineRenderingInfo.depthAttachmentFormat = depthFormat;
            pipelineRenderingInfo.stencilAttachmentFormat = vk::Format::eUndefined;

            // create graphics pipeline ...
            vk::PipelineRasterizationStateCreateInfo rasterizerBack = rasterizer;
            rasterizerBack.cullMode = vk::CullModeFlagBits::eBack;

            vk::GraphicsPipelineCreateInfo pipelineInfo{};
            pipelineInfo.sType = vk::StructureType::eGraphicsPipelineCreateInfo;
            pipelineInfo.pNext = &pipelineRenderingInfo;
            pipelineInfo.stageCount = 2;
            pipelineInfo.pStages = shaderStages;
            pipelineInfo.pVertexInputState = &vertexInputInfo;
            pipelineInfo.pInputAssemblyState = &inputAssembly;
            pipelineInfo.pViewportState = &viewportState;
            pipelineInfo.pRasterizationState = &rasterizerBack;
            pipelineInfo.pMultisampleState = &multisampling;
            pipelineInfo.pDepthStencilState = &depthStencil;
            pipelineInfo.pColorBlendState = &colorBlending;
            pipelineInfo.pDynamicState = &dynamicState;
            pipelineInfo.layout = *lightingPipelineLayout_;

            lightingPipeline_ = vk::raii::Pipeline(device_, nullptr, pipelineInfo);
            
            return true;
        }
        catch (const std::exception& e) 
        {
            Logger::Error("Failed to create lighting pipeline: " + std::string(e.what()));
            return false;
        }
    }

}
