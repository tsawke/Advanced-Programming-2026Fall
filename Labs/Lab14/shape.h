#ifndef SHAPE_H
#define SHAPE_H

class CStereoShape{
private:
    static int numberOfObject;

public:
    CStereoShape();
    CStereoShape(const CStereoShape &other);
    virtual ~CStereoShape() = default;

    virtual double GetArea() const;
    virtual double GetVolume() const;
    virtual void Show() const;
    static int GetNumOfObject();
};

class CCube : public CStereoShape{
private:
    double length;
    double width;
    double height;

public:
    CCube();
    CCube(double length, double width, double height);
    CCube(const CCube &other) = default;

    double GetArea() const override;
    double GetVolume() const override;
    void Show() const override;
};

class CSphere : public CStereoShape{
private:
    double radius;

public:
    CSphere();
    explicit CSphere(double radius);
    CSphere(const CSphere &other) = default;

    double GetArea() const override;
    double GetVolume() const override;
    void Show() const override;
};

#endif
