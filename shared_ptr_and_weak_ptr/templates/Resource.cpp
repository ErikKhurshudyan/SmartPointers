#include "headers/Resource.hpp"

#include "Resource.hpp"

#include <iostream>
#include <utility>

Resource::Resource(std::string name)
    : name_(std::move(name))
{
    std::cout << "Resource created: " << name_ << '\n';
}

Resource::~Resource()
{
    std::cout << "Resource destroyed: " << name_ << '\n';
}

const std::string&
Resource::getName() const noexcept
{
    return name_;
}

void
Resource::use() const
{
    std::cout << "Using resource: " << name_ << '\n';
}

ResourcePtr
createResource(std::string name)
{
    return std::make_shared<Resource>(std::move(name));
}
