#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include "common.h"
#include "glm/gtx/string_cast.hpp"
#include <algorithm>
#include "glm/gtx/string_cast.hpp"

class TreeNode
{
public:
    TreeNode *parent = nullptr;

    bool leaf = false;

    std::vector<TreeNode *> children;
    std::vector<RenderObject *> objects;
    glm::vec4 bounding_volume;
};

class RTree
{
public:
    TreeNode *root = nullptr;

    int degree = 5;

    RTree(std::vector<RenderObject> objects)
    {
        Build(objects);
    }

private:
    void Build(std::vector<RenderObject> objects)
    {
        std::sort(objects.begin(), objects.end(),
                  [](const RenderObject &a, const RenderObject &b)
                  {
                      if (a.position.x != b.position.x)
                          return a.position.x < b.position.x;

                      return a.position.z < b.position.z;
                  });

        std::vector<TreeNode *> currentLevel;

        size_t index = 0;

        while (index < objects.size())
        {
            TreeNode *leaf = new TreeNode();
            leaf->leaf = true;

            for (int i = 0; i < degree && index < objects.size(); i++)
            {
                leaf->objects.push_back(&(objects[index]));
                index++;
            }

            leaf->bounding_volume = ComputeLeafBounds(leaf);

            currentLevel.push_back(leaf);
        }

        while (currentLevel.size() > 1)
        {
            std::vector<TreeNode *> nextLevel;

            size_t i = 0;

            while (i < currentLevel.size())
            {
                TreeNode *parent = new TreeNode();

                for (int j = 0; j < degree && i < currentLevel.size(); j++)
                {
                    parent->children.push_back(currentLevel[i]);
                    currentLevel[i]->parent = parent;
                    i++;
                }

                parent->bounding_volume = MergeChildren(parent);

                nextLevel.push_back(parent);
            }

            currentLevel = std::move(nextLevel);
        }

        root = currentLevel.front();
    };
    glm::vec4 ComputeLeafBounds(TreeNode *node)
    {
        RenderObject *first = node->objects.front();

        glm::vec4 bounds;

        bounds.x = first->position.x - first->bounding_volume.x;
        bounds.y = first->position.z - first->bounding_volume.z;

        bounds.z = first->position.x + first->bounding_volume.x;
        bounds.w = first->position.z + first->bounding_volume.z;

        for (size_t i = 1; i < node->objects.size(); i++)
        {
            RenderObject *object = node->objects[i];

            bounds.x = std::min(bounds.x,
                                object->position.x - object->bounding_volume.x);

            bounds.y = std::min(bounds.y,
                                object->position.z - object->bounding_volume.z);

            bounds.z = std::max(bounds.z,
                                object->position.x + object->bounding_volume.x);

            bounds.w = std::max(bounds.w,
                                object->position.z + object->bounding_volume.z);
        }

        return bounds;
    };
    glm::vec4 MergeChildren(TreeNode *node)
    {

        glm::vec4 bounds = glm::vec4(node->children.front()->bounding_volume);

        for (size_t i = 1; i < node->children.size(); i++)
        {
            TreeNode *child = node->children[i];

            bounds.x = std::min(bounds.x, child->bounding_volume.x);
            bounds.y = std::min(bounds.y, child->bounding_volume.y);

            bounds.z = std::max(bounds.z, child->bounding_volume.z);
            bounds.w = std::max(bounds.w, child->bounding_volume.w);
        }

        return bounds;
    };

public:
    bool intersects(const glm::vec4 &a, const glm::vec4 &b)
    {
        return (a.x <= b.z && a.z >= b.x) &&
               (a.y <= b.w && a.w >= b.y);
    }
    void rangeQuery(TreeNode *root, const glm::vec4 &queryBox, std::vector<RenderObject *> &results)
    {
        if (!root)
            return;

        if (!intersects(root->bounding_volume, queryBox))
        {
            return;
        }

        if (root->leaf)
        {
            for (auto leafObject : root->objects)
            {
                glm::vec4 object_bounding_volume = glm::vec4(leafObject->position.x - leafObject->bounding_volume.x, leafObject->position.z - leafObject->bounding_volume.z, leafObject->position.x + leafObject->bounding_volume.x, leafObject->position.z + leafObject->bounding_volume.z);

                if (intersects(object_bounding_volume, queryBox))
                {
                    results.push_back(leafObject);
                }
            }
            return;
        }

        for (TreeNode *child : root->children)
        {
            rangeQuery(child, queryBox, results);
        }
    }
};
