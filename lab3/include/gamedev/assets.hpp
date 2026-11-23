#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "exceptions.hpp"

namespace gamedev {

// Описание: Лицензия на использование стороннего ассета
class License {
    std::string owner_;
    int expiryYear_;
    bool commercial_;

public:
    License(std::string owner = "internal", int expiryYear = 9999, bool commercial = true)
        : owner_(std::move(owner)), expiryYear_(expiryYear), commercial_(commercial) {}
    bool isValid(int year) const { return year <= expiryYear_; }
    void renew(int years) {
        if (years <= 0) throw InvalidAssetException("Срок продления должен быть положительным");
        expiryYear_ += years;
    }
    bool allowsCommercialUse() const { return commercial_; }
    const std::string& owner() const { return owner_; }
    int expiryYear() const { return expiryYear_; }
};

// Описание: Базовый (абстрактный) игровой ассет
class Asset {
protected:
    int id_;
    std::string name_;
    double sizeKb_;
    License license_;

public:
    Asset(int id, std::string name, double sizeKb, License license = License())
        : id_(id), name_(std::move(name)), sizeKb_(sizeKb), license_(std::move(license)) {
        if (id_ < 0 || name_.empty() || sizeKb_ <= 0) throw InvalidAssetException("Некорректные данные ассета");
    }
    virtual ~Asset() = default;
    int id() const { return id_; }
    const std::string& name() const { return name_; }
    double sizeKb() const { return sizeKb_; }
    virtual std::string type() const = 0;
    virtual double memoryFootprintKb() const { return sizeKb_; }
    void compress(double ratio) {
        if (ratio <= 0 || ratio > 1) throw InvalidAssetException("Коэффициент сжатия должен быть в (0, 1]");
        sizeKb_ *= ratio;
    }
    bool isUsable(int year) const { return license_.isValid(year); }
    void requireUsable(int year) const {
        if (!isUsable(year)) throw LicenseExpiredException("Лицензия на ассет " + name_ + " истекла");
    }
    void renewLicense(int years) { license_.renew(years); }
    std::string describe() const {
        return type() + ": " + name_ + " (" + std::to_string(static_cast<int>(sizeKb_)) + " KB)";
    }
};

// Описание: Текстура (растровое изображение)
class Texture : public Asset {
    int width_;
    int height_;

public:
    Texture(int id, std::string name, int width, int height, License license = License())
        : Asset(id, std::move(name), width * height * 4.0 / 1024.0 / 4.0 + 1, std::move(license)),
          width_(width), height_(height) {
        if (width_ <= 0 || height_ <= 0) throw InvalidAssetException("Некорректный размер текстуры");
    }
    std::string type() const override { return "Texture"; }
    double memoryFootprintKb() const override { return width_ * height_ * 4.0 / 1024.0; }
    void resize(int w, int h) {
        if (w <= 0 || h <= 0) throw InvalidAssetException("Некорректный размер текстуры");
        width_ = w;
        height_ = h;
    }
    bool isPowerOfTwo() const {
        auto p2 = [](int v) { return v > 0 && (v & (v - 1)) == 0; };
        return p2(width_) && p2(height_);
    }
    int width() const { return width_; }
    int height() const { return height_; }
};

// Описание: Трёхмерная модель
class Model3D : public Asset {
    int polygons_;
    bool rigged_;

public:
    Model3D(int id, std::string name, int polygons, License license = License())
        : Asset(id, std::move(name), polygons * 0.05 + 1, std::move(license)), polygons_(polygons), rigged_(false) {
        if (polygons_ <= 0) throw InvalidAssetException("Число полигонов должно быть положительным");
    }
    std::string type() const override { return "Model3D"; }
    double memoryFootprintKb() const override { return polygons_ * 0.05 + (rigged_ ? 64 : 0); }
    void simplify(double ratio) {
        if (ratio <= 0 || ratio >= 1) throw InvalidAssetException("Коэффициент упрощения должен быть в (0, 1)");
        polygons_ = std::max(1, static_cast<int>(polygons_ * ratio));
    }
    void addRig() {
        if (rigged_) throw InvalidAssetException("Модель уже имеет скелет");
        rigged_ = true;
    }
    int polygons() const { return polygons_; }
    bool isRigged() const { return rigged_; }
};

// Описание: Аудиоклип (музыка или звуковой эффект)
class AudioClip : public Asset {
    double durationSec_;
    int sampleRate_;

public:
    AudioClip(int id, std::string name, double durationSec, int sampleRate = 44100, License license = License())
        : Asset(id, std::move(name), durationSec * sampleRate * 2 / 1024.0, std::move(license)),
          durationSec_(durationSec), sampleRate_(sampleRate) {
        if (durationSec_ <= 0 || sampleRate_ <= 0) throw InvalidAssetException("Некорректные параметры аудио");
    }
    std::string type() const override { return "AudioClip"; }
    double memoryFootprintKb() const override { return durationSec_ * sampleRate_ * 2 / 1024.0; }
    void trim(double newDuration) {
        if (newDuration <= 0 || newDuration > durationSec_) throw InvalidAssetException("Некорректная длительность");
        durationSec_ = newDuration;
    }
    void resample(int newRate) {
        if (newRate <= 0) throw InvalidAssetException("Некорректная частота дискретизации");
        sampleRate_ = newRate;
    }
    double durationSec() const { return durationSec_; }
    int sampleRate() const { return sampleRate_; }
};

// Описание: Покадровая анимация
class Animation : public Asset {
    int frames_;
    double fps_;
    bool looping_;

public:
    Animation(int id, std::string name, int frames, double fps, bool looping = false, License license = License())
        : Asset(id, std::move(name), frames * 12.0, std::move(license)), frames_(frames), fps_(fps), looping_(looping) {
        if (frames_ <= 0 || fps_ <= 0) throw InvalidAssetException("Некорректные параметры анимации");
    }
    std::string type() const override { return "Animation"; }
    double durationSec() const { return frames_ / fps_; }
    void changeSpeed(double factor) {
        if (factor <= 0) throw InvalidAssetException("Коэффициент скорости должен быть положительным");
        fps_ *= factor;
    }
    void toggleLooping() { looping_ = !looping_; }
    int frames() const { return frames_; }
    bool isLooping() const { return looping_; }
};

// Описание: Библиотека ассетов проекта с лимитом по памяти
class AssetLibrary {
    std::string name_;
    double memoryLimitKb_;
    std::vector<std::shared_ptr<Asset>> assets_;

public:
    AssetLibrary(std::string name, double memoryLimitKb) : name_(std::move(name)), memoryLimitKb_(memoryLimitKb) {
        if (name_.empty() || memoryLimitKb_ <= 0) throw InvalidProjectDataException("Некорректная библиотека ассетов");
    }
    int count() const { return static_cast<int>(assets_.size()); }
    double totalMemoryKb() const {
        double sum = 0;
        for (const auto& a : assets_) sum += a->memoryFootprintKb();
        return sum;
    }
    void add(std::shared_ptr<Asset> asset) {
        if (!asset) throw InvalidAssetException("Пустой ассет");
        for (const auto& a : assets_)
            if (a->id() == asset->id()) throw InvalidAssetException("Ассет с таким id уже существует");
        if (totalMemoryKb() + asset->memoryFootprintKb() > memoryLimitKb_)
            throw InsufficientResourcesException("Недостаточно памяти для ассета " + asset->name());
        assets_.push_back(std::move(asset));
    }
    std::shared_ptr<Asset> find(int id) const {
        for (const auto& a : assets_)
            if (a->id() == id) return a;
        throw AssetNotFoundException("Ассет не найден");
    }
    void remove(int id) {
        auto it = std::find_if(assets_.begin(), assets_.end(),
                               [id](const std::shared_ptr<Asset>& a) { return a->id() == id; });
        if (it == assets_.end()) throw AssetNotFoundException("Ассет не найден");
        assets_.erase(it);
    }
    int removeExpired(int year) {
        auto before = assets_.size();
        assets_.erase(std::remove_if(assets_.begin(), assets_.end(),
                                     [year](const std::shared_ptr<Asset>& a) { return !a->isUsable(year); }),
                      assets_.end());
        return static_cast<int>(before - assets_.size());
    }
    int countByType(const std::string& type) const {
        return static_cast<int>(std::count_if(assets_.begin(), assets_.end(),
                                              [&type](const std::shared_ptr<Asset>& a) { return a->type() == type; }));
    }
    double memoryUsage() const { return totalMemoryKb() / memoryLimitKb_; }
    const std::string& name() const { return name_; }
};

}  // namespace gamedev
