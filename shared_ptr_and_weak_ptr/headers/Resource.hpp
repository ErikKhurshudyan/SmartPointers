#pragma once

#include <memory>
#include <string>

class Resource {
public:
    explicit Resource(std::string name);
    ~Resource();

    const std::string& getName() const noexcept;
    void use()                   const;

private:
    std::string name_;
};

using ResourcePtr = std::shared_ptr<Resource>;

[[nodiscard]]
ResourcePtr createResource(std::string name);
